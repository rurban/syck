/*
  +----------------------------------------------------------------------+
  | PHP Version 7 / 8                                                    |
  +----------------------------------------------------------------------+
  | Copyright (c) 1997-2025 The PHP Group                                |
  +----------------------------------------------------------------------+
  | This source file is subject to version 3.01 of the PHP license,      |
  | that is bundled with this package in the file LICENSE, and is        |
  | available through the world-wide-web at the following url:           |
  | http://www.php.net/license/3_01.txt                                  |
  | If you did not receive a copy of the PHP license and are unable to   |
  | obtain it through the world-wide-web, please send a note to          |
  | license@php.net so we can mail you a copy immediately.               |
  +----------------------------------------------------------------------+
  | Authors: Why the lucky stiff                                         |
  |          Alexey Zakhlestin <indeyets@gmail.com>                      |
  |          Re-worked for PHP 7/8 by Reini Urban <rurban@cpan.org>      |
  +----------------------------------------------------------------------+
*/

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <php.h>
#include <zend_exceptions.h>
#include <zend_interfaces.h>
#include <php_ini.h>
#include <ext/standard/info.h>
#include <ext/date/php_date.h>
#include <math.h>

#include <syck.h>
#include "php_syck.h"

#define PHP_SYCK_VERSION "0.9.5-dev"

/* ---------- Exception class ---------- */
#define PHP_SYCK_EXCEPTION_PARENT_LC   "unexpectedvalueexception"
#define PHP_SYCK_EXCEPTION_NAME        "SyckException"

static zend_class_entry *syck_exception_entry;

ZEND_BEGIN_ARG_INFO_EX(arginfo_syck_load, 0, 0, 1)
    ZEND_ARG_INFO(0, string)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_syck_dump, 0, 0, 1)
    ZEND_ARG_INFO(0, variable)
ZEND_END_ARG_INFO()

static zend_class_entry *php_syck_get_exception_base(void)
{
    zend_string *key = zend_string_init(PHP_SYCK_EXCEPTION_PARENT_LC,
                                        sizeof(PHP_SYCK_EXCEPTION_PARENT_LC)-1, 0);
    zend_class_entry *ce = zend_hash_find_ptr(CG(class_table), key);
    zend_string_release(key);
    /* zend_exception_get_default() was removed with PHP 8.5 */
    return ce ? ce : zend_ce_exception;
}

/* call a method or function, ignoring the result without ret */
static int psx_call(zval *obj, const char *name, zval *ret, uint32_t argc, zval *argv)
{
    zval fname, tmp;
    int rc;

    ZVAL_UNDEF(&tmp);
    ZVAL_STRING(&fname, name);
    rc = call_user_function(NULL, obj, &fname, ret ? ret : &tmp, argc, argv);
    zval_ptr_dtor(&fname);
    if (!ret)
        zval_ptr_dtor(&tmp);
    return rc;
}

/* ---------- parser extra ---------- */

/*
 * The symbol table of the parser stores a zval pointer per node. A node
 * may be used by several parents, with aliases, or by none, with parser
 * errors. So all of them are owned by this list, and freed with it.
 */
typedef struct {
    zval  **nodes;
    size_t  count;
    size_t  alloc;
    zval  **merges;         /* the nodes of merge keys */
    size_t  merge_count;
    size_t  merge_alloc;
    int     failed;
} php_syck_parser_xtra;

static zval *psx_new_node(SyckParser *p)
{
    php_syck_parser_xtra *px = (php_syck_parser_xtra *)p->bonus;
    zval *zv = emalloc(sizeof(zval));

    ZVAL_NULL(zv);
    if (px->count == px->alloc) {
        px->alloc = px->alloc ? px->alloc * 2 : 64;
        px->nodes = safe_erealloc(px->nodes, px->alloc, sizeof(zval *), 0);
    }
    px->nodes[px->count++] = zv;
    return zv;
}

static void psx_add_merge(SyckParser *p, zval *zv)
{
    php_syck_parser_xtra *px = (php_syck_parser_xtra *)p->bonus;

    if (px->merge_count == px->merge_alloc) {
        px->merge_alloc = px->merge_alloc ? px->merge_alloc * 2 : 8;
        px->merges = safe_erealloc(px->merges, px->merge_alloc, sizeof(zval *), 0);
    }
    px->merges[px->merge_count++] = zv;
}

static int psx_is_merge(SyckParser *p, const zval *zv)
{
    const php_syck_parser_xtra *px = (const php_syck_parser_xtra *)p->bonus;
    size_t i;

    for (i = 0; i < px->merge_count; i++) {
        if (px->merges[i] == zv)
            return 1;
    }
    return 0;
}

static void psx_free(php_syck_parser_xtra *px)
{
    size_t i;

    for (i = 0; i < px->count; i++) {
        zval_ptr_dtor(px->nodes[i]);
        efree(px->nodes[i]);
    }
    if (px->nodes)
        efree(px->nodes);
    if (px->merges)
        efree(px->merges);
}

static zval *psx_child(SyckParser *p, SYMID id)
{
    zval *zv = NULL;

    if (!id || !syck_lookup_sym(p, id, (char **)&zv))
        return NULL;
    return zv;
}

/* the current line, for the error messages. Not when it left the buffer */
static int psx_line_len(const SyckParser *p)
{
    const char *s = p->lineptr;
    int len = 0;

    if (!s || !p->buffer || s < p->buffer || s >= p->limit)
        return 0;
    while (s + len < p->limit && s[len] != '\0' && s[len] != '\n' && s[len] != '\r' && len < 255)
        len++;
    return len;
}

static void psx_throw(SyckParser *p, const char *fmt, const char *arg)
{
    php_syck_parser_xtra *px = (php_syck_parser_xtra *)p->bonus;
    char *msg;

    px->failed = 1;
    /* silence second exceptions */
    if (EG(exception))
        return;
    spprintf(&msg, 0, fmt, arg);
    {
        const int len = psx_line_len(p);
        zend_throw_exception_ex(syck_exception_entry, 0, "%s on line %d, col %ld: '%.*s'",
                                msg, (int)p->linect + 1,
                                len && p->cursor >= p->lineptr ? (long)(p->cursor - p->lineptr) : 0L,
                                len, len ? p->lineptr : "");
    }
    efree(msg);
}

/* the class of a !php/array::Class, !php/hash::Class or !php/object::Class */
static zend_class_entry *psx_lookup_class(SyckParser *p, const char *name,
                                          zend_class_entry *iface, const char *iface_name)
{
    zend_string *cn = zend_string_init(name, strlen(name), 0);
    zend_class_entry *ce = zend_lookup_class(cn);

    zend_string_release(cn);
    if (!ce) {
        psx_throw(p, "Couldn't find %s class", name);
        return NULL;
    }
    if (!instanceof_function(ce, iface)) {
        char *msg;
        spprintf(&msg, 0, "Class %s doesn't implement %s", name, iface_name);
        psx_throw(p, "%s", msg);
        efree(msg);
        return NULL;
    }
    return ce;
}

static void psx_wakeup(zval *o)
{
    if (zend_hash_str_exists(&Z_OBJCE_P(o)->function_table, "__wakeup", sizeof("__wakeup")-1))
        psx_call(o, "__wakeup", NULL, 0, NULL);
}

/* 190:20:30 and 190:20:30.15 */
static double psx_base60(SyckNode *n)
{
    char *ptr, *end;
    double total = 0, sixty = 1;

    syck_str_blow_away_commas(n);
    ptr = n->data.str->ptr;
    end = ptr + n->data.str->len;
    while (end > ptr) {
        char *colon = end - 1;
        while (colon >= ptr && *colon != ':')
            colon--;
        if (colon >= ptr)
            *colon = '\0';
        total += zend_strtod(colon + 1, NULL) * sixty;
        sixty *= 60;
        end = colon;
    }
    return total;
}

static int psx_bool(const char *s, size_t len)
{
    static const char *const yes[] = { "y", "yes", "true", "on" };
    static const char *const no[]  = { "n", "no", "false", "off" };
    size_t i;

    for (i = 0; i < sizeof(yes) / sizeof(yes[0]); i++) {
        if (strlen(yes[i]) == len && strncasecmp(s, yes[i], len) == 0)
            return 1;
        if (strlen(no[i]) == len && strncasecmp(s, no[i], len) == 0)
            return 0;
    }
    return -1;
}

static void psx_scalar(SyckParser *p, SyckNode *n, zval *o)
{
    const char *tid = n->type_id;
    char *ptr = n->data.str->ptr ? n->data.str->ptr : "";
    const size_t len = n->data.str->ptr ? (size_t)n->data.str->len : 0;

    if (tid == NULL || strcmp(tid, "str") == 0) {
        ZVAL_STRINGL(o, ptr, len);
    } else if (strcmp(tid, "null") == 0) {
        ZVAL_NULL(o);
    } else if (strcmp(tid, "bool#yes") == 0) {
        ZVAL_TRUE(o);
    } else if (strcmp(tid, "bool#no") == 0) {
        ZVAL_FALSE(o);
    } else if (strcmp(tid, "bool") == 0) {
        /* explicit !bool */
        const int b = psx_bool(ptr, len);
        if (b < 0)
            psx_throw(p, "!bool specified, but value \"%s\" is incorrect", ptr);
        else
            ZVAL_BOOL(o, b);
    } else if (strcmp(tid, "int#hex") == 0) {
        syck_str_blow_away_commas(n);
        ZVAL_LONG(o, ZEND_STRTOL(n->data.str->ptr, NULL, 16));
    } else if (strcmp(tid, "int#oct") == 0) {
        const char *s;
        syck_str_blow_away_commas(n);
        s = n->data.str->ptr;
        /* 0o17 with YAML 1.2 */
        if (s[0] == '0' && (s[1] == 'o' || s[1] == 'O'))
            s += 2;
        ZVAL_LONG(o, ZEND_STRTOL(s, NULL, 8));
    } else if (strcmp(tid, "int#base60") == 0) {
        ZVAL_LONG(o, (zend_long)psx_base60(n));
    } else if (strcmp(tid, "int") == 0) {
        syck_str_blow_away_commas(n);
        ZVAL_LONG(o, ZEND_STRTOL(n->data.str->ptr, NULL, 10));
    } else if (strcmp(tid, "float") == 0 || strcmp(tid, "float#fix") == 0 ||
               strcmp(tid, "float#exp") == 0) {
        syck_str_blow_away_commas(n);
        ZVAL_DOUBLE(o, zend_strtod(n->data.str->ptr, NULL));
    } else if (strcmp(tid, "float#base60") == 0) {
        ZVAL_DOUBLE(o, psx_base60(n));
    } else if (strcmp(tid, "float#nan") == 0) {
        ZVAL_DOUBLE(o, ZEND_NAN);
    } else if (strcmp(tid, "float#inf") == 0) {
        ZVAL_DOUBLE(o, ZEND_INFINITY);
    } else if (strcmp(tid, "float#neginf") == 0) {
        ZVAL_DOUBLE(o, -ZEND_INFINITY);
    } else if (strncmp(tid, "timestamp", 9) == 0 || strcasecmp(tid, "php/object::DateTime") == 0) {
        zval param, ret;
        ZVAL_UNDEF(&ret);
        ZVAL_STRINGL(&param, ptr, len);
        if (psx_call(NULL, "date_create", &ret, 1, &param) == SUCCESS && Z_TYPE(ret) == IS_OBJECT) {
            ZVAL_COPY_VALUE(o, &ret);
        } else {
            /* no valid date */
            zval_ptr_dtor(&ret);
            ZVAL_STRINGL(o, ptr, len);
        }
        zval_ptr_dtor(&param);
    } else if (strncmp(tid, "php/object::", 12) == 0) {
        /* A class packed into a string. Only with Serializable */
        zend_class_entry *ce = psx_lookup_class(p, tid + 12, zend_ce_serializable, "Serializable");
        if (ce && object_init_ex(o, ce) == SUCCESS) {
            zval param;
            ZVAL_STRINGL(&param, ptr, len);
            psx_call(o, "unserialize", NULL, 1, &param);
            zval_ptr_dtor(&param);
        }
    } else if (strcmp(tid, "merge") == 0) {
        ZVAL_STRINGL(o, ptr, len);
        psx_add_merge(p, o);
    } else {
        if (strcmp(tid, "default") != 0 && strcmp(tid, "binary") != 0)
            php_error(E_NOTICE, "syck extension didn't handle %s type => treating as a string", tid);
        ZVAL_STRINGL(o, ptr, len);
    }
}

/* is the tag of a seq or map something else */
static int psx_unknown_tag(const char *tid, const char *plain, const char *php)
{
    return tid != NULL && strcmp(tid, plain) != 0 && strcmp(tid, php) != 0;
}

/* is the array a list: 0, 1, 2, ... */
static int psex_is_list(HashTable *ht)
{
    zend_ulong idx = 0, num;
    zend_string *key;

    ZEND_HASH_FOREACH_KEY(ht, num, key) {
        if (key || num != idx)
            return 0;
        idx++;
    } ZEND_HASH_FOREACH_END();
    return 1;
}

/* a merge key: add the entries of the map, or of the maps in the seq */
static void psx_merge(zval *o, zval *val)
{
    if (Z_TYPE_P(val) != IS_ARRAY)
        return;
    if (psex_is_list(Z_ARRVAL_P(val)) && zend_hash_num_elements(Z_ARRVAL_P(val)) > 0) {
        zval *item;
        ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(val), item) {
            if (Z_TYPE_P(item) == IS_ARRAY)
                zend_hash_merge(Z_ARRVAL_P(o), Z_ARRVAL_P(item), zval_add_ref, 0);
        } ZEND_HASH_FOREACH_END();
    } else {
        zend_hash_merge(Z_ARRVAL_P(o), Z_ARRVAL_P(val), zval_add_ref, 0);
    }
}

/* ---------- Syck -> PHP node handler ---------- */
static SYMID php_syck_handler(SyckParser *p, SyckNode *n)
{
    zval *o = psx_new_node(p);
    long i;

    /* no more calls into PHP after an exception */
    if (EG(exception))
        return syck_add_sym(p, (char *)o);

    switch (n->kind) {
    case syck_str_kind:
        psx_scalar(p, n, o);
        break;

    case syck_seq_kind:
        if (n->type_id != NULL && strncmp(n->type_id, "php/array::", 11) == 0) {
            /* a class which implements ArrayAccess */
            zend_class_entry *ce = psx_lookup_class(p, n->type_id + 11, zend_ce_arrayaccess, "ArrayAccess");
            if (!ce || object_init_ex(o, ce) != SUCCESS)
                break;
            for (i = 0; i < n->data.list->idx && !EG(exception); i++) {
                zval *val = psx_child(p, syck_seq_read(n, i));
                zval args[2];
                ZVAL_LONG(&args[0], i);
                if (val)
                    ZVAL_COPY_VALUE(&args[1], val);
                else
                    ZVAL_NULL(&args[1]);
                psx_call(o, "offsetSet", NULL, 2, args);
            }
            psx_wakeup(o);
            break;
        }
        if (psx_unknown_tag(n->type_id, "seq", "php/array"))
            php_error(E_NOTICE, "syck extension didn't handle sequence of %s type. treating as php/array", n->type_id);
        array_init_size(o, (uint32_t)n->data.list->idx);
        for (i = 0; i < n->data.list->idx; i++) {
            zval *val = psx_child(p, syck_seq_read(n, i));
            if (val) {
                Z_TRY_ADDREF_P(val);
                add_next_index_zval(o, val);
            } else {
                add_next_index_null(o);
            }
        }
        break;

    case syck_map_kind:
        if (n->type_id != NULL && strncmp(n->type_id, "php/hash::", 10) == 0) {
            /* a class which implements ArrayAccess */
            zend_class_entry *ce = psx_lookup_class(p, n->type_id + 10, zend_ce_arrayaccess, "ArrayAccess");
            if (!ce || object_init_ex(o, ce) != SUCCESS)
                break;
            for (i = 0; i < n->data.pairs->idx && !EG(exception); i++) {
                zval *key = psx_child(p, syck_map_read(n, map_key, i));
                zval *val = psx_child(p, syck_map_read(n, map_value, i));
                zval args[2];
                if (!key || (Z_TYPE_P(key) != IS_STRING && Z_TYPE_P(key) != IS_LONG))
                    continue;
                ZVAL_COPY_VALUE(&args[0], key);
                if (val)
                    ZVAL_COPY_VALUE(&args[1], val);
                else
                    ZVAL_NULL(&args[1]);
                psx_call(o, "offsetSet", NULL, 2, args);
            }
            psx_wakeup(o);
            break;
        }
        if (psx_unknown_tag(n->type_id, "map", "php/hash"))
            php_error(E_NOTICE, "syck extension didn't handle map of %s type. treating as php/hash", n->type_id);
        array_init_size(o, (uint32_t)n->data.pairs->idx);
        for (i = 0; i < n->data.pairs->idx; i++) {
            zval *key = psx_child(p, syck_map_read(n, map_key, i));
            zval *val = psx_child(p, syck_map_read(n, map_value, i));
            zval null;
            if (!key)
                continue;
            if (!val) {
                ZVAL_NULL(&null);
                val = &null;
            }
            if (psx_is_merge(p, key)) {
                psx_merge(o, val);
            } else if (Z_TYPE_P(key) == IS_LONG) {
                Z_TRY_ADDREF_P(val);
                zend_hash_index_update(Z_ARRVAL_P(o), Z_LVAL_P(key), val);
            } else if (Z_TYPE_P(key) == IS_STRING) {
                Z_TRY_ADDREF_P(val);
                zend_symtable_update(Z_ARRVAL_P(o), Z_STR_P(key), val);
            }
        }
        break;
    }
    return syck_add_sym(p, (char *)o);
}

static SyckNode *php_syck_badanchor_handler(SyckParser *p, const char *str)
{
    psx_throw(p, "bad anchor \"%s\"", str);
    return syck_new_str("", scalar_plain);
}

static void php_syck_ehandler(SyckParser *p, const char *str)
{
    psx_throw(p, "%s", str);
}

/* ---------- emitter extra ---------- */

#define TAG_NULL  "tag:yaml.org,2002:null"
#define TAG_BOOL  "tag:yaml.org,2002:bool"
#define TAG_INT   "tag:yaml.org,2002:int"
#define TAG_FLOAT "tag:yaml.org,2002:float"
#define TAG_STR   "tag:yaml.org,2002:str"
#define TAG_TIME  "tag:yaml.org,2002:timestamp#iso8601"

#define PSEX_MAX_DEPTH 255

/* The emitter takes the index into the stack as id of the node to emit */
typedef struct {
    char   *output;
    size_t  output_size;
    size_t  output_alloc;
    size_t  level;
    zval    stack[PSEX_MAX_DEPTH + 1];
} php_syck_emitter_xtra;

static void psex_add_output(php_syck_emitter_xtra *px, const char *data, size_t len)
{
    if (px->output_size + len > px->output_alloc) {
        while (px->output_size + len > px->output_alloc)
            px->output_alloc += 8192;
        px->output = erealloc(px->output, px->output_alloc);
    }
    memcpy(px->output + px->output_size, data, len);
    px->output_size += len;
}

static void psex_emit_null(SyckEmitter *e)
{
    syck_emit_scalar(e, TAG_NULL, scalar_none, 0, 0, 0, "~", 1);
}

/* emit the value as item, below the current one */
static void psex_emit_item(SyckEmitter *e, zval *zv)
{
    php_syck_emitter_xtra *px = (php_syck_emitter_xtra *)e->bonus;

    ZVAL_DEREF(zv);
    ZVAL_COPY_VALUE(&px->stack[++px->level], zv);
    syck_emit_item(e, (st_data_t)(uintptr_t)px->level);
    px->level--;
}

static void psex_emit_array(SyckEmitter *e, zval *zv)
{
    HashTable *ht = Z_ARRVAL_P(zv);
    const int list = psex_is_list(ht);
    /* short and flat arrays are emitted inline */
    int flat = zend_hash_num_elements(ht) <= 6;
    zend_string *key;
    zend_ulong num;
    zval *val;

    if (flat) {
        ZEND_HASH_FOREACH_VAL(ht, val) {
            ZVAL_DEREF(val);
            if (Z_TYPE_P(val) == IS_ARRAY || Z_TYPE_P(val) == IS_OBJECT)
                flat = 0;
        } ZEND_HASH_FOREACH_END();
    }

    if (list) {
        syck_emit_seq(e, NULL, flat ? seq_inline : seq_none);
        ZEND_HASH_FOREACH_VAL(ht, val) {
            psex_emit_item(e, val);
        } ZEND_HASH_FOREACH_END();
    } else {
        syck_emit_map(e, NULL, flat ? map_inline : map_none);
        ZEND_HASH_FOREACH_KEY_VAL(ht, num, key, val) {
            zval k;
            if (key)
                ZVAL_STR(&k, key);
            else
                ZVAL_LONG(&k, (zend_long)num);
            psex_emit_item(e, &k);
            psex_emit_item(e, val);
        } ZEND_HASH_FOREACH_END();
    }
    syck_emit_end(e);
}

static void psex_emit_object(SyckEmitter *e, zval *zv)
{
    zend_class_entry *ce = Z_OBJCE_P(zv);
    zval ret;

    ZVAL_UNDEF(&ret);
    if (instanceof_function(ce, php_date_get_interface_ce())) {
        /* DateTime is encoded as timestamp */
        zval fmt;
        ZVAL_STRING(&fmt, "Y-m-d\\TH:i:sP");
        if (psx_call(zv, "format", &ret, 1, &fmt) == SUCCESS && Z_TYPE(ret) == IS_STRING)
            syck_emit_scalar(e, TAG_TIME, scalar_none, 0, 0, 0, Z_STRVAL(ret), Z_STRLEN(ret));
        else
            psex_emit_null(e);
        zval_ptr_dtor(&fmt);
    } else if (instanceof_function(ce, zend_ce_serializable) &&
               psx_call(zv, "serialize", &ret, 0, NULL) == SUCCESS && Z_TYPE(ret) == IS_STRING) {
        /* A class which implements Serializable */
        char *tag;
        spprintf(&tag, 0, "tag:php:object::%s", ZSTR_VAL(ce->name));
        syck_emit_scalar(e, tag, scalar_2quote, 0, 0, 0, Z_STRVAL(ret), Z_STRLEN(ret));
        efree(tag);
    } else {
        psex_emit_null(e);
    }
    zval_ptr_dtor(&ret);
}

/* ---------- PHP -> Syck emitter handler ---------- */
static void php_syck_emitter_handler(SyckEmitter *e, st_data_t id)
{
    php_syck_emitter_xtra *px = (php_syck_emitter_xtra *)e->bonus;
    zval *zv = &px->stack[(uintptr_t)id];
    char buf[64];

    switch (Z_TYPE_P(zv)) {
    case IS_TRUE:
        syck_emit_scalar(e, TAG_BOOL, scalar_none, 0, 0, 0, "true", 4);
        break;

    case IS_FALSE:
        syck_emit_scalar(e, TAG_BOOL, scalar_none, 0, 0, 0, "false", 5);
        break;

    case IS_LONG:
        snprintf(buf, sizeof(buf), ZEND_LONG_FMT, Z_LVAL_P(zv));
        syck_emit_scalar(e, TAG_INT, scalar_none, 0, 0, 0, buf, strlen(buf));
        break;

    case IS_DOUBLE: {
        const double d = Z_DVAL_P(zv);
        if (isnan(d)) {
            strcpy(buf, ".nan");
        } else if (isinf(d)) {
            strcpy(buf, d > 0 ? ".inf" : "-.inf");
        } else {
            /* the shortest exact representation, always as float */
            int prec;
            for (prec = 1; prec <= 17; prec++) {
                php_gcvt(d, prec, '.', 'e', buf);
                if (zend_strtod(buf, NULL) == d)
                    break;
            }
            if (!strpbrk(buf, ".e"))
                strcat(buf, ".0");
        }
        syck_emit_scalar(e, TAG_FLOAT, scalar_none, 0, 0, 0, buf, strlen(buf));
        break;
    }

    case IS_STRING:
        syck_emit_scalar(e, TAG_STR, scalar_2quote, 0, 0, 0, Z_STRVAL_P(zv), Z_STRLEN_P(zv));
        break;

    case IS_ARRAY:
        /* no recursive arrays, and not too deep */
        if (px->level >= PSEX_MAX_DEPTH || (Z_REFCOUNTED_P(zv) && Z_IS_RECURSIVE_P(zv))) {
            psex_emit_null(e);
            break;
        }
        if (Z_REFCOUNTED_P(zv))
            Z_PROTECT_RECURSION_P(zv);
        psex_emit_array(e, zv);
        if (Z_REFCOUNTED_P(zv))
            Z_UNPROTECT_RECURSION_P(zv);
        break;

    case IS_OBJECT:
        psex_emit_object(e, zv);
        break;

    case IS_NULL:
    default:
        /* also resources */
        psex_emit_null(e);
        break;
    }
}

static void php_syck_output_handler(SyckEmitter *e, const char *str, long len)
{
    psex_add_output((php_syck_emitter_xtra *)e->bonus, str, (size_t)len);
}

/* {{{ proto mixed syck_load(string yaml)
   Return the PHP value of a YAML string */
PHP_FUNCTION(syck_load)
{
    char *str;
    size_t str_len;
    php_syck_parser_xtra extra = {0};
    SyckParser *p;
    SYMID root;
    zval *zv;

    if (zend_parse_parameters(ZEND_NUM_ARGS(), "s", &str, &str_len) == FAILURE)
        return;

    p = syck_new_parser();
    p->bonus = &extra;
    /* the YAML 1.0 types, as timestamps, merge keys, yes and no */
    syck_parser_set_default_version(p, 1, 0);
    syck_parser_handler(p, php_syck_handler);
    syck_parser_bad_anchor_handler(p, php_syck_badanchor_handler);
    syck_parser_error_handler(p, php_syck_ehandler);
    syck_parser_implicit_typing(p, 1);
    syck_parser_taguri_expansion(p, 0);

    syck_parser_str(p, str, (long)str_len, NULL);
    root = syck_parse(p);

    zv = extra.failed || EG(exception) ? NULL : psx_child(p, root);
    if (zv)
        ZVAL_COPY(return_value, zv);
    else
        ZVAL_NULL(return_value);

    p->bonus = NULL;
    syck_free_parser(p);
    psx_free(&extra);
}
/* }}} */

/* {{{ proto string syck_dump(mixed variable)
   Convert the PHP value into a YAML string */
PHP_FUNCTION(syck_dump)
{
    zval *arg;
    php_syck_emitter_xtra *extra;
    SyckEmitter *e;

    if (zend_parse_parameters(ZEND_NUM_ARGS(), "z", &arg) == FAILURE)
        return;

    extra = ecalloc(1, sizeof(php_syck_emitter_xtra));
    ZVAL_DEREF(arg);
    ZVAL_COPY_VALUE(&extra->stack[++extra->level], arg);

    e = syck_new_emitter();
    syck_emitter_set_default_version(e, 1, 0);
    e->bonus = extra;
    syck_emitter_handler(e, php_syck_emitter_handler);
    syck_output_handler(e, php_syck_output_handler);

    syck_emit(e, (st_data_t)(uintptr_t)extra->level);
    syck_emitter_flush(e, 0);

    /* the bonus is not ours to free with the emitter */
    e->bonus = NULL;
    syck_free_emitter(e);

    if (extra->output)
        ZVAL_STRINGL(return_value, extra->output, extra->output_size);
    else
        ZVAL_EMPTY_STRING(return_value);
    if (extra->output)
        efree(extra->output);
    efree(extra);
}
/* }}} */

/* ---------- module table ---------- */
static const zend_function_entry syck_functions[] = {
    PHP_FE(syck_load, arginfo_syck_load)
    PHP_FE(syck_dump, arginfo_syck_dump)
    PHP_FE_END
};

static const zend_module_dep syck_deps[] = {
    ZEND_MOD_REQUIRED("spl")
    ZEND_MOD_REQUIRED("date")
    ZEND_MOD_END
};

zend_module_entry syck_module_entry = {
    STANDARD_MODULE_HEADER_EX, NULL,
    syck_deps,
    "syck",
    syck_functions,
    PHP_MINIT(syck),
    NULL, NULL, NULL,
    PHP_MINFO(syck),
    PHP_SYCK_VERSION,
    STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_SYCK
#ifdef ZTS
ZEND_TSRMLS_CACHE_DEFINE()
#endif
ZEND_GET_MODULE(syck)
#endif

PHP_MINIT_FUNCTION(syck)
{
    zend_class_entry ce;
    INIT_CLASS_ENTRY(ce, PHP_SYCK_EXCEPTION_NAME, NULL);
    syck_exception_entry =
        zend_register_internal_class_ex(&ce, php_syck_get_exception_base());
    return SUCCESS;
}

PHP_MINFO_FUNCTION(syck)
{
    php_info_print_table_start();
    php_info_print_table_header(2, "Extension version", PHP_SYCK_VERSION);
    php_info_print_table_header(2, "Syck library version", SYCK_VERSION);
    php_info_print_table_end();
}

/*
 * Local variables:
 * tab-width: 4
 * c-basic-offset: 4
 * End:
 * vim600: noet sw=4 ts=4 fdm=marker
 * vim<600: noet sw=4 ts=4
 */
