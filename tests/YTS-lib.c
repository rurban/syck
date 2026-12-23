//
// YTS-lib.c
//
// Copyright (C) 2004 why the lucky stiff
//
// Well, this is the Yaml Testing Suite in the form of a plain C
// API.  Basically, this is as good as C integration gets for Syck.
// You've got to have a symbol table around.  From there, you can
// query your data.
//

#include "syck.h"
#include "CuTest.h"
#include "YTS-lib.h"
#include <string.h>
#include <sys/stat.h>

const TestNode end_node = {T_END, NULL, NULL, NULL, 0};

int file_exists(const char *fn) {
  struct stat st;
  if (stat(fn, &st) != 0)
    return 0;
  return S_ISREG(st.st_mode) || S_ISLNK(st.st_mode);
}
int dir_exists(const char *fn) {
  struct stat st;
  if (stat(fn, &st) != 0)
    return 0;
  return S_ISDIR(st.st_mode);
}

SYMID
syck_copy_handler(SyckParser *p, SyckNode *n) {
  int i = 0;
  TestNode *tn = S_ALLOC_N(TestNode, 1);

  switch (n->kind) {
  case syck_str_kind:
    tn->type = T_STR;
    tn->key = syck_strndup(n->data.str->ptr, n->data.str->len);
    tn->value = 0;
    tn->style = n->data.str->style;
    break;

  case syck_seq_kind: {
    TestNode *val;
    TestNode *seq = S_ALLOC_N(TestNode, n->data.list->idx + 1);
    tn->type = T_SEQ;
    tn->key = NULL;
    tn->style = (enum scalar_style)n->data.list->style;
    for (i = 0; i < n->data.list->idx; i++) {
      SYMID oid = syck_seq_read(n, i);
      syck_lookup_sym(p, oid, (char **)&val);
      seq[i] = val[0];
    }
    seq[n->data.list->idx] = end_node;
    tn->value = seq;
  } break;

  case syck_map_kind: {
    TestNode *val;
    TestNode *map =
        S_ALLOC_N(TestNode, (n->data.pairs->idx * 2) + 1);
    tn->type = T_MAP;
    tn->key = NULL;
    tn->style = (enum scalar_style)n->data.pairs->style;
    for (i = 0; i < n->data.pairs->idx; i++) {
      SYMID oid = syck_map_read(n, map_key, i);
      syck_lookup_sym(p, oid, (char **)&val);
      map[i * 2] = val[0];

      oid = syck_map_read(n, map_value, i);
      syck_lookup_sym(p, oid, (char **)&val);
      map[(i * 2) + 1] = val[0];
    }
    map[n->data.pairs->idx * 2] = end_node;
    tn->value = map;
  } break;
  default:
    break;
  }

  if (!p->syms) {
    TestNode *doc = S_ALLOC_N(TestNode, 1);
    doc->type = T_DOC;
    doc->style = 0;
    doc->tag = NULL;
    doc->key = NULL;
    doc->value = NULL;
    if (p->buffer != NULL &&
        p->limit - p->buffer >= 4 &&
        strEQc(p->buffer, "---\n")) {
      doc->style = 1;
    }
    /* a %YAML directive needs the --- */
    if (p->version_major || p->version_minor) {
      doc->style = 1;
    }
    (void)syck_add_sym(p, (char *)doc); // as symid 1
  }

  tn->tag = NULL;
  if (n->type_id != NULL) {
    tn->tag = syck_strndup(n->type_id, strlen(n->type_id));
  }
  return syck_add_sym(p, (char *)tn);
}

enum st_retval
syck_free_copies(SHIM(const char *key), void *_tn,
                 SHIM(void *arg)) {
  TestNodeDyn *tn = (TestNodeDyn *)_tn;
  UNUSED(key);
  UNUSED(arg);
  if (tn != NULL) {
    switch (tn->type) {
    case T_STR:
      S_FREE(tn->key);
      break;

    case T_SEQ:
    case T_MAP:
      S_FREE(tn->value);
      break;

    case T_DOC:
    case T_ALI:
    case T_END:
    default:
      break;
    }
    if (tn->tag != NULL)
      S_FREE(tn->tag);
    S_FREE(tn);
  }
  tn = NULL;
  return ST_CONTINUE;
}

/*
 * Assertion which compares a YAML document with an
 * equivalent set of test_node structs.
 * s1 is the expected event stream, s2 the parsed stream.
 */
void
CuStreamCompareX(CuTest *tc, const TestNode *s1, TestNode *s2) {
  int i = 0;
  while (1) {
    CuAssertIntEquals(tc, s1[i].type, s2[i].type);
    if (s1[i].type == T_END)
      return;
    if (s2[i].type == T_END)
      CuFail(tc, "parsed stream ended prematurely");
    if (s1[i].tag != 0 && s2[i].tag != 0)
      CuAssertStrEquals(tc, s1[i].tag, (char*)s2[i].tag);
    switch (s1[i].type) {
    case T_ALI:
    case T_STR:
      CuAssertStrEquals(tc, s1[i].key, (char*)s2[i].key);
      break;
    case T_SEQ:
    case T_MAP:
      CuStreamCompareX(tc, s1[i].value, s2[i].value);
      break;
    case T_DOC:
    case T_END:
    default:
      break;
    }
    i++;
  }
}

static int default_major = SYCK_YAML_MAJOR;
static int default_minor = SYCK_YAML_MINOR;

/* The YAML version of CuStreamCompare and CuRoundTrip, without a %YAML directive */
void
CuSetDefaultVersion(int major, int minor) {
  default_major = major;
  default_minor = minor;
}

void
CuStreamCompare(CuTest *tc, const char *yaml, const TestNode *stream) {
  CuStreamCompareLen(tc, yaml, strlen(yaml), stream);
}

/* With the length for UTF-16 or UTF-32 documents */
void
CuStreamCompareLen(CuTest *tc, const char *yaml, long len, const TestNode *stream) {
  int doc_ct = 0;
  TestNode *ystream = S_ALLOC_N(TestNode, doc_ct + 1);

  /* Set up parser */
  SyckParser *parser = syck_new_parser();
  syck_parser_str(parser, (char *)yaml, len, NULL);
  syck_parser_set_default_version(parser, default_major, default_minor);
  syck_parser_handler(parser, syck_copy_handler);
  syck_parser_error_handler(parser, NULL);
  syck_parser_implicit_typing(parser, 1);
  syck_parser_taguri_expansion(parser, 1);

  /* Parse all streams */
  while (1) {
    TestNode *ydoc;
    SYMID oid = syck_parse(parser);
    int res;

    if (!oid) { // syntax error, no nodes added
      fprintf(stderr, "Syntax error\n");
      break;
    }
    if (parser->eof == 1)
      break;

    /* Add document to stream */
    res = syck_lookup_sym(parser, oid, (char **)&ydoc);
    if (0 == res)
      break;

    ystream[doc_ct] = ydoc[0];
    doc_ct++;
    S_REALLOC_N(ystream, TestNode, doc_ct + 1);
  }
  ystream[doc_ct] = end_node;

  /* Traverse the struct and the symbol table side-by-side */
  /* DEBUG: y( stream, 0 ); y( ystream, 0 ); */
  CuStreamCompareX(tc, stream, ystream);

  /* Free the node tables and the parser */
  S_FREE(ystream);
  if (parser->syms != NULL)
    st_foreach(parser->syms, syck_free_copies, 0);
  syck_free_parser(parser);
}

/*
 * Setup for testing N->Y->N.
 */
void
test_output_handler(SyckEmitter *emitter, const char *str, long len) {
  CuString *dest = (CuString *)emitter->bonus;
  CuStringAppendLen(dest, str, len);
}

SYMID
build_symbol_table(SyckEmitter *emitter, TestNode *node) {
  switch (node->type) {
  case T_SEQ:
  case T_MAP: {
    int i = 0;
    while (node->value[i].type != T_END) {
      build_symbol_table(emitter, &node->value[i]);
      i++;
    }
    }
    return syck_emitter_mark_node(emitter, (st_data_t)node);

  case T_STR:
  case T_DOC:
  case T_ALI:
  case T_END:
  default:
    break;
  }
  return 0;
}

void test_emitter_handler(SyckEmitter *emitter, st_data_t data) {
  TestNode *node = (TestNode *)data;
  switch (node->type) {
  case T_ALI:
  case T_STR:
    syck_emit_scalar(emitter, node->tag, scalar_none, 0, 0, 0, node->key,
                     strlen(node->key));
    break;
  case T_SEQ: {
    int i = 0;
    syck_emit_seq(emitter, node->tag, seq_none);
    while (node->value[i].type != T_END) {
      syck_emit_item(emitter, (st_data_t)&node->value[i]);
      i++;
    }
    syck_emit_end(emitter);
  } break;
  case T_MAP: {
    int i = 0;
    syck_emit_map(emitter, node->tag, map_none);
    while (node->value[i].type != T_END) {
      syck_emit_item(emitter, (st_data_t)&node->value[i]);
      i++;
    }
    syck_emit_end(emitter);
  } break;
  case T_DOC:
    syck_emitter_write( emitter, "--- ", 4 );
    break;
  case T_END:
  default:
    break;
  }
}

/* round-trip the stream only, not the yaml */
void
CuRoundTrip(CuTest *tc, TestNode *stream) {
  int i = 0;
  CuString *cs = CuStringNew();
  SyckEmitter *emitter = syck_new_emitter();

  /* Calculate anchors and tags */
  build_symbol_table(emitter, stream);

  /* Build the stream */
  syck_output_handler(emitter, test_output_handler);
  syck_emitter_handler(emitter, test_emitter_handler);
  syck_emitter_set_default_version(emitter, default_major, default_minor);
  emitter->use_header = 1;
  emitter->bonus = cs;
  while (stream[i].type != T_END) {
    syck_emit(emitter, (st_data_t)&stream[i]);
    syck_emitter_flush(emitter, 0);
    i++;
  }

  /* Reload the stream and compare */
  /* printf( "-- output for %s --\n%s\n--- end of output --\n", tc->name,
   * cs->buffer ); */
  CuStreamCompare(tc, cs->buffer, stream);
  CuStringFree(cs);

  syck_free_emitter(emitter);
}

/* TODO: some YTS test.event props missing. And =ALI for *anchor. */
void emit_stream(CuString *cs, TestNode *s) {
  int i = 0;
  while (1) {
    TestNode *n = &s[i];
    switch (n->type) {
    case T_STR:
      CuStringAppend(cs, "=VAL ");
      // TODO anchor
      if (n->tag) {
        if (strncmp(n->tag, "x-private:", 10) == 0)
          CuStringAppendFormat(cs, "<tag:yaml.org,2002:%s> ", &n->tag[10]);
        else
          CuStringAppendFormat(cs, "<%s> ", n->tag);
      }
      if (n->style == scalar_1quote || n->style == scalar_2quote || n->style == scalar_2quote_1)
        CuStringAppend(cs, "'");
      else if (n->style == scalar_fold)
        CuStringAppend(cs, ">");
      else if (n->style == scalar_literal)
        CuStringAppend(cs, "|");
      else // none, plain
        CuStringAppend(cs, ":");
      CuStringAppendEscaped(cs, n->key);
      CuStringAppendLen(cs, "\n", 1);
      break;
    case T_SEQ:
      if (n->style == 1)
        CuStringAppend(cs, "+SEQ []\n");
      else
        CuStringAppend(cs, "+SEQ\n");
      emit_stream(cs, n->value);
      CuStringAppend(cs, "-SEQ\n");
      break;
    case T_MAP:
      if (n->style == 1)
        CuStringAppend(cs, "+MAP {}\n");
      else
        CuStringAppend(cs, "+MAP\n");
      emit_stream(cs, n->value);
      CuStringAppend(cs, "-MAP\n");
      break;
    case T_ALI:
      CuStringAppend(cs, "=ALI *");
      CuStringAppendEscaped(cs, n->key);
      CuStringAppendLen(cs, "\n", 1);
      break;
    case T_END:
      return;
    case T_DOC:
    default:
      break;
    }
    if (n->type == T_END)
      return;
    i++;
  }
}

/*
 * The nodes of the current document, which the parser did not attach to
 * a parent yet. That is the root node, or with a parser error all the
 * nodes so far.
 */
struct open_nodes {
  SYMID *ids;
  int count, capa;
};

static void open_nodes_remove(struct open_nodes *open, SYMID id) {
  for (int i = open->count - 1; i >= 0; i--) {
    if (open->ids[i] == id) {
      open->count--;
      S_MEMMOVE(&open->ids[i], &open->ids[i + 1], SYMID, open->count - i);
      return;
    }
  }
}

/*
 * The parse hook for the event stream, to get the events of all parsed nodes
 * even with a parser error, when there is no root node. GH #10
 */
static SYMID
syck_event_handler(SyckParser *p, SyckNode *n) {
  struct open_nodes *open = (struct open_nodes *)p->bonus;
  SYMID id;
  int i;

  if (n->kind == syck_seq_kind) {
    for (i = 0; i < n->data.list->idx; i++)
      open_nodes_remove(open, syck_seq_read(n, i));
  } else if (n->kind == syck_map_kind) {
    for (i = 0; i < n->data.pairs->idx; i++) {
      open_nodes_remove(open, syck_map_read(n, map_key, i));
      open_nodes_remove(open, syck_map_read(n, map_value, i));
    }
  }
  id = syck_copy_handler(p, n);
  if (open->count == open->capa) {
    open->capa += 16;
    S_REALLOC_N(open->ids, SYMID, open->capa);
  }
  open->ids[open->count++] = id;
  return id;
}

/* The events of the parsed nodes of a document. Not closed with a parser error. */
static void emit_doc_events(CuString *ev, SyckParser *p,
                            const struct open_nodes *open, int complete) {
  TestNode *doc;
  if (p->syms && syck_lookup_sym(p, 1, (char **)&doc) && doc->type == T_DOC && doc->style)
    CuStringAppend(ev, "+DOC ---\n");
  else
    CuStringAppend(ev, "+DOC\n");
  for (int i = 0; i < open->count; i++) {
    TestNode *tn;
    if (syck_lookup_sym(p, open->ids[i], (char **)&tn)) {
      TestNode node[2] = {*tn, end_node};
      emit_stream(ev, node);
    }
  }
  if (complete)
    CuStringAppend(ev, "-DOC\n");
}

static void yts_parser_error_handler(SyckParser *p, const char *msg) {
  // ignore all errors when we know it should fail
  fprintf(stderr, "Error at [Line %d, Col %ld]: %s\n",
        p->linect,
        p->cursor - p->lineptr,
        msg );
}

/* parses the in.yaml, builds an event stream, and emits it to a cs string.
 */
void test_yaml_and_stream(CuString *cs, const char *yaml, CuString *ev,
                          int should_fail)
{
    SyckEmitter *emitter = syck_new_emitter();
    TestNode *ystream = S_ALLOC_N(TestNode, 2);
    struct open_nodes open = {NULL, 0, 0};
    int doc_ct = 0;
    int failed = 0;
    int i = 0;

    /* Set up parser */
    SyckParser *parser = syck_new_parser();
    syck_parser_str_auto(parser, yaml, NULL);
    syck_parser_handler(parser, syck_event_handler);
    parser->bonus = &open;
    if (should_fail)
      syck_parser_error_handler(parser, yts_parser_error_handler);
    else
      syck_parser_error_handler(parser, NULL);
    syck_parser_implicit_typing(parser, 1);
    syck_parser_taguri_expansion(parser, 1);

    emitter->headless = 1;
    CuStringAppend(ev, "+STR\n");

    /* Parse all documents */
    while (1) {
        TestNode *ydoc;
        SYMID oid;
        int res;

        open.count = 0;
        oid = syck_parse(parser); // ie root node
        if (parser->eof == 1) // no more docs
            break;
        /* no document without any node */
        if (oid || open.count)
            emit_doc_events(ev, parser, &open, oid != 0);
        if (!oid) { // syntax error, no root node
            failed = 1;
            break;
        }

        /* Add document to stream */
        res = syck_lookup_sym(parser, oid, (char **)&ydoc);
        if (0 == res) {
            fprintf(stderr, "ERROR: no root node %lu found\n", oid);
            break;
        }
        {
          TestNode *ydoc1;
          int has_doc = syck_lookup_sym(parser, 1, (char **)&ydoc1);
          if (has_doc && ydoc1->type == T_DOC) {
            /* prepend the DOC stream at 1 when not YAML 1.2 */
            if ((parser->version_major || parser->version_minor)
                && !(parser->version_major == 1 && parser->version_minor == 2)) {
              emitter->headless = 0;
              emitter->use_header = 1;
              emitter->version_major = parser->version_major;
              emitter->version_minor = parser->version_minor;
            }
            emitter->doctype = parser->doctype;
            S_REALLOC_N(ystream, TestNode, doc_ct + 2);
            ystream[doc_ct++] = *ydoc1;
            ystream[doc_ct++] = *ydoc;
          }
          else {
            ystream[doc_ct++] = *ydoc;
          }
        }
        S_REALLOC_N(ystream, TestNode, doc_ct + 1);
    }
    ystream[doc_ct] = end_node;

    // print it
    puts(cs->buffer);

    if (doc_ct) {
      build_symbol_table(emitter, ystream);

      /* Build the stream */
      syck_output_handler(emitter, test_output_handler);
      syck_emitter_handler(emitter, test_emitter_handler);
      emitter->bonus = cs;
      {
          int start = 0;
          if (ystream[0].type == T_DOC) {
              if (ystream[0].style) {
                  syck_emitter_write(emitter, "--- ", 4);
              }
              start = 1;
          }
          for (i = start; ystream[i].type != T_END; i++) {
            syck_emit(emitter, (st_data_t)&ystream[i]);
          }
      }
      syck_emit_end(emitter);
      syck_emitter_flush(emitter, 0);
    }
    if (!failed)
      CuStringAppend(ev, "-STR\n");

    S_FREE(open.ids);
    S_FREE(ystream);
    if (parser->syms != NULL)
        st_foreach(parser->syms, syck_free_copies, 0);
    syck_free_parser(parser);
    syck_free_emitter(emitter);
}

// max linelength 256!
CuString *CuSlurpFile(FILE *fh) {
    CuString *cs = CuStringNew();
    char buf[256];
    while (fgets(buf, sizeof(buf), fh)) {
        CuStringAppend(cs, buf);
    }
    return cs;
}

int compare_cs(CuTest *tc, FILE *fh, const CuString *cs) {
    CuString *file_cs = CuSlurpFile(fh);
    if (tc) {
      CuAssertStrEquals(tc, file_cs->buffer, cs->buffer);
      CuStringFree(file_cs);
      return 0;
    } else {
      if (strcmp(file_cs->buffer, cs->buffer) == 0) {
        CuStringFree(file_cs);
        return 0;
      }
      // TODO diff
      fprintf(stderr, "expected <\n%s> but was <\n%s>\n", file_cs->buffer, cs->buffer);
      CuStringFree(file_cs);
      return 1;
    }
}
