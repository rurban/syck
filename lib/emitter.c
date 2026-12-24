/*
 * emitter.c
 *
 * $Author: why $
 * $Date: 2005-09-20 09:20:40 +0300 (Tue, 20 Sep 2005) $
 *
 * Copyright (C) 2003 why the lucky stiff
 * 
 * All Base64 code from Ruby's pack.c.
 * Ruby is Copyright (C) 1993-2003 Yukihiro Matsumoto 
 */
#include "syck.h"
#include <assert.h>

#define DEFAULT_ANCHOR_FORMAT "id%03d"

const char hex_table[] =
"0123456789ABCDEF";
static char b64_table[] =
"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/*
 * Built-in base64 (from Ruby's pack.c)
 */
char *
syck_base64enc( char *s, long len )
{
    long i = 0;
    int padding = '=';
    char *buff = S_ALLOC_N(char, 1 + len * 4 / 3 + 6);

    while (len >= 3) {
        buff[i++] = b64_table[077 & (*s >> 2)];
        buff[i++] = b64_table[077 & (((*s << 4) & 060) | ((s[1] >> 4) & 017))];
        buff[i++] = b64_table[077 & (((s[1] << 2) & 074) | ((s[2] >> 6) & 03))];
        buff[i++] = b64_table[077 & s[2]];
        s += 3;
        len -= 3;
    }
    if (len == 2) {
        buff[i++] = b64_table[077 & (*s >> 2)];
        buff[i++] = b64_table[077 & (((*s << 4) & 060) | ((s[1] >> 4) & 017))];
        buff[i++] = b64_table[077 & (((s[1] << 2) & 074) | (('\0' >> 6) & 03))];
        buff[i++] = padding;
    }
    else if (len == 1) {
        buff[i++] = b64_table[077 & (*s >> 2)];
        buff[i++] = b64_table[077 & (((*s << 4) & 060) | (('\0' >> 4) & 017))];
        buff[i++] = padding;
        buff[i++] = padding;
    }
    buff[i++] = '\0';
    return buff;
}

/* Supports now binary data */
char *
syck_base64dec( char *s, long len, long *out_len )
{
    int a = -1,b = -1,c = 0,d;
    static int first = 1;
    static int b64_xtable[256];
    char *ptr = syck_strndup( s, len );
    char *end = ptr;
    const char *send = s + len;

    assert(end != NULL);
    if (first) {
        int i;
        first = 0;

        for (i = 0; i < 256; i++) {
            b64_xtable[i] = -1;
        }
        for (i = 0; i < 64; i++) {
            b64_xtable[(int)b64_table[i]] = i;
        }
    }
    /* The table is indexed by unsigned chars, and nothing is read
       behind the input, which needs no ending \0. CVE-2026-57075 */
    while (s < send) {
        while (s < send && (s[0] == '\r' || s[0] == '\n')) { s++; }
        if (s >= send) break;
        if ((a = b64_xtable[(unsigned char)s[0]]) == -1) break;
        if (s + 1 >= send || (b = b64_xtable[(unsigned char)s[1]]) == -1) break;
        if (s + 2 >= send || (c = b64_xtable[(unsigned char)s[2]]) == -1) break;
        if (s + 3 >= send || (d = b64_xtable[(unsigned char)s[3]]) == -1) break;
        *end++ = a << 2 | b >> 4;
        *end++ = b << 4 | c >> 2;
        *end++ = c << 6 | d;
        s += 4;
    }
    if (a != -1 && b != -1) {
        if (s + 2 < send && s[2] == '=')
        *end++ = a << 2 | b >> 4;
        if (c != -1 && s + 3 < send && s[3] == '=') {
        *end++ = a << 2 | b >> 4;
        *end++ = b << 4 | c >> 2;
        }
    }
    *end = '\0';
    /*RSTRING(buf)->len = ptr - RSTRING(buf)->ptr;*/
    *out_len = end - ptr;
    return ptr;
}

/*
 * Allocate an emitter
 */
__attribute__malloc__
SyckEmitter *
syck_new_emitter(void)
{
    SyckEmitter *e;
    e = S_ALLOC( SyckEmitter );
    e->headless = 0;
    e->use_header = 0;
    e->version_major = 0;
    e->version_minor = 0;
    e->default_major = SYCK_YAML_MAJOR;
    e->default_minor = SYCK_YAML_MINOR;
    e->doctype = 0;
    e->sort_keys = 0;
    e->anchor_format = NULL;
    e->explicit_typing = 0;
    e->best_width = 80;
    e->style = scalar_none;
    e->stage = doc_open;
    e->indent = 2;
    e->level = -1;
    e->depth = 0;
    e->max_depth = 512;
    e->anchors = NULL;
    e->markers = NULL;
    e->anchored = NULL;
    e->bufsize = SYCK_BUFFERSIZE;
    e->buffer = NULL;
    e->marker = NULL;
    e->bufpos = 0;
    e->emitter_handler = NULL;
    e->output_handler = NULL;
    e->lvl_idx = 0;
    e->lvl_capa = ALLOC_CT;
    e->levels = S_ALLOC_N( SyckLevel, e->lvl_capa );
    syck_emitter_reset_levels( e );
    e->permit_duplicate_refs = EMITTER_PERMIT_DUPLICATE_REFS;
    e->bonus = NULL;
    e->preserve_style = 0;
    e->column = 0;
    e->whitespace = 1;
    e->indention = 1;
    e->docs = 0;
    return e;
}

#ifdef HAVE_RUBY_ST_H
static int
syck_st_free_anchors( st_data_t key, st_data_t name,
                    st_data_t arg )
#else
static enum st_retval
syck_st_free_anchors( SHIM(const char *key), void *name,
                      SHIM(void *arg) )
#endif
{
    UNUSED(key);
    UNUSED(arg);
    S_FREE( name );
    return ST_CONTINUE;
}

static void
syck_emitter_st_free( SyckEmitter *e )
{
    /*
     * Free the anchor tables
     */
    if ( e->anchors != NULL )
    {
        st_foreach( e->anchors, syck_st_free_anchors, 0UL );
        st_free_table( e->anchors );
        e->anchors = NULL;
    }

    if ( e->anchored != NULL )
    {
        st_free_table( e->anchored );
        e->anchored = NULL;
    }

    /*
     * Free the markers tables
     */
    if ( e->markers != NULL )
    {
        st_free_table( e->markers );
        e->markers = NULL;
    }
}

SyckLevel *
syck_emitter_current_level( SyckEmitter *e )
{
    return &e->levels[e->lvl_idx-1];
}

SyckLevel *
syck_emitter_parent_level( SyckEmitter *e )
{
    return &e->levels[e->lvl_idx-2];
}

void
syck_emitter_pop_level( SyckEmitter *e )
{
    assert(e);
    /* The root level should never be popped */
    if ( e->lvl_idx <= 1 ) return;

    e->lvl_idx -= 1;
    S_FREE( e->levels[e->lvl_idx].domain );
}

void
syck_emitter_add_level( SyckEmitter *e, int len, enum syck_level_status status )
{
    assert(e);
    if ( e->lvl_idx + 1 > e->lvl_capa )
    {
        e->lvl_capa += ALLOC_CT;
        S_REALLOC_N( e->levels, SyckLevel, e->lvl_capa );
    }

    //assert(len > e->levels[e->lvl_idx-1].spaces );
    e->levels[e->lvl_idx].spaces = len;
    e->levels[e->lvl_idx].ncount = 0;
    e->levels[e->lvl_idx].anctag = 0;
    e->levels[e->lvl_idx].domain = syck_strndup( e->levels[e->lvl_idx-1].domain, strlen( e->levels[e->lvl_idx-1].domain ) );
    e->levels[e->lvl_idx].status = status;
    e->levels[e->lvl_idx].anchor = NULL;
    e->levels[e->lvl_idx].tag = NULL;
    e->lvl_idx += 1;
}

void
syck_emitter_reset_levels( SyckEmitter *e )
{
    while ( e->lvl_idx > 1 )
    {
        syck_emitter_pop_level( e );
    }

    if ( e->lvl_idx < 1 )
    {
        e->lvl_idx = 1;
        e->levels[0].spaces = -1;
        e->levels[0].ncount = 0;
        e->levels[0].anctag = 0;
        e->levels[0].domain = syck_strndup( "", 0 );
        e->levels[0].anchor = NULL;
        e->levels[0].tag = NULL;
    }
    e->levels[0].status = syck_lvl_header;
}

void
syck_emitter_handler( SyckEmitter *e, SyckEmitterHandler hdlr )
{
    e->emitter_handler = hdlr;
}

void
syck_output_handler( SyckEmitter *e, SyckOutputHandler hdlr )
{
    e->output_handler = hdlr;
}

/*
 * The YAML version of the implicit types, without a %YAML directive.
 * The default is the latest version 1.2. Set it to 1.1 or 1.0 for readers
 * of the old types, as with syck_parser_set_default_version().
 */
void
syck_emitter_set_default_version( SyckEmitter *e, int major, int minor )
{
    e->default_major = major;
    e->default_minor = minor;
}

void
syck_free_emitter( SyckEmitter *e )
{
    /*
     * Free tables
     */
    syck_emitter_st_free( e );
    syck_emitter_reset_levels( e );
    S_FREE( e->levels[0].domain );
    S_FREE( e->levels );
    if ( e->buffer != NULL )
    {
        S_FREE( e->buffer );
    }
    S_FREE( e );
}

void
syck_emitter_clear( SyckEmitter *e )
{
    if ( e->buffer == NULL )
    {
        e->buffer = S_ALLOC_N( char, e->bufsize );
        S_MEMZERO( e->buffer, char, e->bufsize );
    }
    e->buffer[0] = '\0';
    e->marker = e->buffer;
    e->bufpos = 0;
}

/*
 * Raw write to the emitter buffer.
 */
void
syck_emitter_write( SyckEmitter *e, const char *str, long len )
{
    long at;
    assert(str);
    if ( e->buffer == NULL )
    {
        syck_emitter_clear( e );
    }
    /*
     * Flush if at end of buffer
     */
    at = e->marker - e->buffer;
    if ( (size_t)(len + at) >= e->bufsize - 1)
    {
        syck_emitter_flush( e, 0 );
	for (;;) {
	    long rest = (e->bufsize - 1) - (e->marker - e->buffer);
	    if (len <= rest) break;
	    S_MEMCPY( e->marker, str, char, rest );
	    e->marker += rest;
	    str += rest;
	    len -= rest;
	    syck_emitter_flush( e, 0 );
	}
    }

    /*
     * Write to buffer
     */
    S_MEMCPY( e->marker, str, char, len );
    e->marker += len;
    e->marker[0] = '\0';
}

/*
 * Write a chunk of data out.
 */
void
syck_emitter_flush( SyckEmitter *e, long check_room )
{
    /*
     * Check for enough space in the buffer for check_room length.
     */
    if ( check_room > 0 )
    {
        if ( (e->bufsize - 1) > ( e->marker - e->buffer ) + (size_t)check_room )
        {
            return;
        }
    }
    else
    {
        check_room = (e->bufsize - 1);
    }

    /*
     * Commit buffer.
     */
    if ( check_room > e->marker - e->buffer )
    {
        check_room = e->marker - e->buffer;
    }
    (e->output_handler)( e, e->buffer, check_room );
    e->bufpos += check_room;
    e->marker -= check_room;
}

/*
 * The preserve_style mode: the nodes are written in their given styles, with
 * their anchors and tags, in the layout of libyaml. As the yaml-test-suite
 * expects it in its out.yaml.
 */
void
syck_emitter_preserve_style( SyckEmitter *e, int flag )
{
    e->preserve_style = flag;
}

/* UTF-8, with the end of the string as NUL */
#define PS_AT(p, end, i)  ( (p) + (i) < (end) ? (unsigned char)(p)[i] : 0 )
#define PS_IS_SPACE(p, end)  ( PS_AT(p, end, 0) == ' ' )
#define PS_IS_BLANK(p, end)  ( PS_AT(p, end, 0) == ' ' || PS_AT(p, end, 0) == '\t' )

static int
ps_width( const char *p, const char *end )
{
    const unsigned char c = PS_AT(p, end, 0);
    int w = ( c & 0x80 ) == 0x00 ? 1 :
            ( c & 0xE0 ) == 0xC0 ? 2 :
            ( c & 0xF0 ) == 0xE0 ? 3 :
            ( c & 0xF8 ) == 0xF0 ? 4 : 1;
    if ( p + w > end ) w = end - p;
    return w > 0 ? w : 1;
}

static int
ps_is_break( const char *p, const char *end )
{
    const unsigned char c = PS_AT(p, end, 0);
    return c == '\r' || c == '\n' ||
        ( c == 0xC2 && PS_AT(p, end, 1) == 0x85 ) ||
        ( c == 0xE2 && PS_AT(p, end, 1) == 0x80 &&
          ( PS_AT(p, end, 2) == 0xA8 || PS_AT(p, end, 2) == 0xA9 ) );
}

static int
ps_is_blankz( const char *p, const char *end )
{
    return p >= end || PS_IS_BLANK(p, end) || ps_is_break( p, end ) || *p == '\0';
}

static int
ps_is_printable( const char *p, const char *end )
{
    const unsigned char c = PS_AT(p, end, 0), c1 = PS_AT(p, end, 1), c2 = PS_AT(p, end, 2);
    return c == 0x0A || ( c >= 0x20 && c <= 0x7E ) ||
        ( c == 0xC2 && c1 >= 0xA0 ) ||
        ( c > 0xC2 && c < 0xED ) ||
        ( c == 0xED && c1 < 0xA0 ) ||
        c == 0xEE ||
        ( c == 0xEF && !( c1 == 0xBB && c2 == 0xBF ) &&
          !( c1 == 0xBF && ( c2 == 0xBE || c2 == 0xBF ) ) );
}

static void
ps_put( SyckEmitter *e, const char *str, long len )
{
    long i;
    syck_emitter_write( e, str, len );
    for ( i = 0; i < len; i++ )
    {
        if ( ( (unsigned char)str[i] & 0xC0 ) != 0x80 ) e->column++;
    }
}

static void
ps_break( SyckEmitter *e )
{
    syck_emitter_write( e, "\n", 1 );
    e->column = 0;
}

/* a line break of the scalar */
static void
ps_write_break( SyckEmitter *e, const char *p, int w )
{
    if ( *p == '\n' )
    {
        ps_break( e );
    }
    else
    {
        syck_emitter_write( e, p, w );
        e->column = 0;
    }
}

static void
ps_indent( SyckEmitter *e, int indent )
{
    if ( indent < 0 ) indent = 0;
    if ( !e->indention || e->column > indent ||
         ( e->column == indent && !e->whitespace ) )
    {
        ps_break( e );
    }
    while ( e->column < indent )
    {
        ps_put( e, " ", 1 );
    }
    e->whitespace = 1;
    e->indention = 1;
}

static void
ps_indicator( SyckEmitter *e, const char *indicator, int need_whitespace,
              int is_whitespace, int is_indention )
{
    if ( need_whitespace && !e->whitespace )
    {
        ps_put( e, " ", 1 );
    }
    ps_put( e, indicator, strlen( indicator ) );
    e->whitespace = is_whitespace;
    e->indention = ( e->indention && is_indention );
}

/* the kind of the parent of a node */
#define PS_ROOT(e)    ( (e)->lvl_idx == 2 )
#define PS_IN_MAP(p)  ( (p)->status == syck_lvl_map || (p)->status == syck_lvl_mapx )
#define PS_KEY(e, p)  ( !PS_ROOT(e) && PS_IN_MAP(p) && (p)->ncount % 2 == 1 )

/* tag:yaml.org,2002:str as !!str, x-private:foo as !foo, the rest verbatim */
static void
ps_tag( SyckEmitter *e, const char *tag )
{
    static const char yaml_prefix[] = "tag:" YAML_DOMAIN ":";
    if ( !e->whitespace )
    {
        ps_put( e, " ", 1 );
    }
    if ( *tag == '\0' || strcmp( tag, "!" ) == 0 )
    {
        ps_put( e, "!", 1 );
    }
    else if ( strncmp( tag, yaml_prefix, sizeof(yaml_prefix) - 1 ) == 0 )
    {
        ps_put( e, "!!", 2 );
        ps_put( e, tag + sizeof(yaml_prefix) - 1, strlen( tag ) - ( sizeof(yaml_prefix) - 1 ) );
    }
    else if ( strncmp( tag, "x-private:", 10 ) == 0 )
    {
        ps_put( e, "!", 1 );
        ps_put( e, tag + 10, strlen( tag ) - 10 );
    }
    else if ( *tag == '!' )
    {
        ps_put( e, tag, strlen( tag ) );
    }
    else
    {
        ps_put( e, "!<", 2 );
        ps_put( e, tag, strlen( tag ) );
        ps_put( e, ">", 1 );
    }
    e->whitespace = 0;
    e->indention = 0;
}

/* the anchor and tag of the node */
static void
ps_properties( SyckEmitter *e, SyckLevel *lvl )
{
    if ( lvl->anchor != NULL )
    {
        ps_indicator( e, "&", 1, 0, 0 );
        ps_put( e, lvl->anchor, strlen( lvl->anchor ) );
        e->whitespace = 0;
        e->indention = 0;
        lvl->anchor = NULL;
    }
    if ( lvl->tag != NULL )
    {
        ps_tag( e, lvl->tag );
        lvl->tag = NULL;
    }
}

struct ps_scalar {
    int multiline;
    int flow_plain_allowed;
    int block_plain_allowed;
    int single_quoted_allowed;
    int block_allowed;
};

static void
ps_analyze_scalar( struct ps_scalar *a, const char *str, long len )
{
    const char *p = str, *end = str + len;
    int block_indicators = 0, flow_indicators = 0, line_breaks = 0, special_characters = 0;
    int leading_space = 0, leading_break = 0, trailing_space = 0, trailing_break = 0;
    int break_space = 0, space_break = 0, tabs = 0;
    int preceded_by_whitespace = 1, followed_by_whitespace;
    int previous_space = 0, previous_break = 0;

    if ( len == 0 )
    {
        a->multiline = 0;
        a->flow_plain_allowed = 0;
        a->block_plain_allowed = 1;
        a->single_quoted_allowed = 1;
        a->block_allowed = 0;
        return;
    }
    if ( len >= 3 && ( strncmp( str, "---", 3 ) == 0 || strncmp( str, "...", 3 ) == 0 ) )
    {
        block_indicators = 1;
        flow_indicators = 1;
    }
    followed_by_whitespace = ps_is_blankz( p + ps_width( p, end ), end );

    while ( p < end )
    {
        const int w = ps_width( p, end );
        const unsigned char c = (unsigned char)*p;
        if ( p == str )
        {
            if ( strchr( "#,[]{}&*!|>'\"%@`", c ) != NULL )
            {
                flow_indicators = 1;
                block_indicators = 1;
            }
            if ( c == '?' || c == ':' )
            {
                flow_indicators = 1;
                if ( followed_by_whitespace ) block_indicators = 1;
            }
            if ( c == '-' && followed_by_whitespace )
            {
                flow_indicators = 1;
                block_indicators = 1;
            }
        }
        else
        {
            if ( strchr( ",?[]{}", c ) != NULL )
            {
                flow_indicators = 1;
            }
            if ( c == ':' )
            {
                flow_indicators = 1;
                if ( followed_by_whitespace ) block_indicators = 1;
            }
            if ( c == '#' && preceded_by_whitespace )
            {
                flow_indicators = 1;
                block_indicators = 1;
            }
        }
        /* non-ASCII is escaped. A tab too, but in a block scalar */
        if ( c == '\t' )
        {
            tabs = 1;
        }
        else if ( !ps_is_printable( p, end ) || c >= 0x80 )
        {
            special_characters = 1;
        }
        if ( ps_is_break( p, end ) )
        {
            line_breaks = 1;
        }
        if ( c == ' ' )
        {
            if ( p == str ) leading_space = 1;
            if ( p + w == end ) trailing_space = 1;
            if ( previous_break ) break_space = 1;
            previous_space = 1;
            previous_break = 0;
        }
        else if ( ps_is_break( p, end ) )
        {
            if ( p == str ) leading_break = 1;
            if ( p + w == end ) trailing_break = 1;
            if ( previous_space ) space_break = 1;
            previous_space = 0;
            previous_break = 1;
        }
        else
        {
            previous_space = 0;
            previous_break = 0;
        }
        preceded_by_whitespace = ps_is_blankz( p, end );
        p += w;
        if ( p < end )
        {
            followed_by_whitespace = ps_is_blankz( p + ps_width( p, end ), end );
        }
    }

    a->multiline = line_breaks;
    a->flow_plain_allowed = 1;
    a->block_plain_allowed = 1;
    a->single_quoted_allowed = 1;
    a->block_allowed = 1;
    if ( leading_space || leading_break || trailing_space || trailing_break )
    {
        a->flow_plain_allowed = 0;
        a->block_plain_allowed = 0;
    }
    if ( trailing_space )
    {
        a->block_allowed = 0;
    }
    if ( break_space )
    {
        a->flow_plain_allowed = 0;
        a->block_plain_allowed = 0;
        a->single_quoted_allowed = 0;
    }
    if ( space_break || special_characters )
    {
        a->flow_plain_allowed = 0;
        a->block_plain_allowed = 0;
        a->single_quoted_allowed = 0;
        a->block_allowed = 0;
    }
    if ( tabs )
    {
        a->flow_plain_allowed = 0;
        a->block_plain_allowed = 0;
        a->single_quoted_allowed = 0;
    }
    if ( line_breaks )
    {
        a->flow_plain_allowed = 0;
        a->block_plain_allowed = 0;
    }
    if ( flow_indicators )
    {
        a->flow_plain_allowed = 0;
    }
    if ( block_indicators )
    {
        a->block_plain_allowed = 0;
    }
}

static void
ps_write_plain( SyckEmitter *e, int indent, const char *str, long len, int allow_breaks )
{
    const char *p = str, *end = str + len;
    int spaces = 0, breaks = 0;

    if ( !e->whitespace && len > 0 )
    {
        ps_put( e, " ", 1 );
    }
    while ( p < end )
    {
        const int w = ps_width( p, end );
        if ( PS_IS_SPACE(p, end) )
        {
            if ( allow_breaks && !spaces && e->column > e->best_width &&
                 !PS_IS_SPACE(p + 1, end) )
            {
                ps_indent( e, indent );
            }
            else
            {
                ps_put( e, p, w );
            }
            spaces = 1;
        }
        else if ( ps_is_break( p, end ) )
        {
            if ( !breaks && *p == '\n' )
            {
                ps_break( e );
            }
            ps_write_break( e, p, w );
            e->indention = 1;
            breaks = 1;
        }
        else
        {
            if ( breaks )
            {
                ps_indent( e, indent );
            }
            ps_put( e, p, w );
            e->indention = 0;
            spaces = 0;
            breaks = 0;
        }
        p += w;
    }
    e->whitespace = 0;
    e->indention = 0;
}

static void
ps_write_single_quoted( SyckEmitter *e, int indent, const char *str, long len, int allow_breaks )
{
    const char *p = str, *end = str + len;
    int spaces = 0, breaks = 0;

    ps_indicator( e, "'", 1, 0, 0 );
    while ( p < end )
    {
        const int w = ps_width( p, end );
        if ( PS_IS_SPACE(p, end) )
        {
            if ( allow_breaks && !spaces && e->column > e->best_width &&
                 p != str && p + 1 != end && !PS_IS_SPACE(p + 1, end) )
            {
                ps_indent( e, indent );
            }
            else
            {
                ps_put( e, p, w );
            }
            spaces = 1;
        }
        else if ( ps_is_break( p, end ) )
        {
            if ( !breaks && *p == '\n' )
            {
                ps_break( e );
            }
            ps_write_break( e, p, w );
            e->indention = 1;
            breaks = 1;
        }
        else
        {
            if ( breaks )
            {
                ps_indent( e, indent );
            }
            if ( *p == '\'' )
            {
                ps_put( e, "'", 1 );
            }
            ps_put( e, p, w );
            e->indention = 0;
            spaces = 0;
            breaks = 0;
        }
        p += w;
    }
    if ( breaks )
    {
        ps_indent( e, indent );
    }
    ps_indicator( e, "'", 0, 0, 0 );
    e->whitespace = 0;
    e->indention = 0;
}

static void
ps_write_double_quoted( SyckEmitter *e, int indent, const char *str, long len, int allow_breaks )
{
    const char *p = str, *end = str + len;
    int spaces = 0;

    ps_indicator( e, "\"", 1, 0, 0 );
    while ( p < end )
    {
        const int w = ps_width( p, end );
        const unsigned char c = (unsigned char)*p;
        if ( !ps_is_printable( p, end ) || c >= 0x80 || ps_is_break( p, end ) ||
             c == '"' || c == '\\' )
        {
            unsigned long value;
            char buf[20];
            int k;
            value = ( c & 0x80 ) == 0x00 ? ( c & 0x7F ) :
                    ( c & 0xE0 ) == 0xC0 ? ( c & 0x1F ) :
                    ( c & 0xF0 ) == 0xE0 ? ( c & 0x0F ) :
                    ( c & 0xF8 ) == 0xF0 ? ( c & 0x07 ) : c;
            for ( k = 1; k < w; k++ )
            {
                value = ( value << 6 ) + ( (unsigned char)p[k] & 0x3F );
            }
            switch ( value )
            {
                case 0x00: ps_put( e, "\\0", 2 ); break;
                case 0x07: ps_put( e, "\\a", 2 ); break;
                case 0x08: ps_put( e, "\\b", 2 ); break;
                case 0x09: ps_put( e, "\\t", 2 ); break;
                case 0x0A: ps_put( e, "\\n", 2 ); break;
                case 0x0B: ps_put( e, "\\v", 2 ); break;
                case 0x0C: ps_put( e, "\\f", 2 ); break;
                case 0x0D: ps_put( e, "\\r", 2 ); break;
                case 0x1B: ps_put( e, "\\e", 2 ); break;
                case 0x22: ps_put( e, "\\\"", 2 ); break;
                case 0x5C: ps_put( e, "\\\\", 2 ); break;
                case 0x85: ps_put( e, "\\N", 2 ); break;
                case 0xA0: ps_put( e, "\\_", 2 ); break;
                case 0x2028: ps_put( e, "\\L", 2 ); break;
                case 0x2029: ps_put( e, "\\P", 2 ); break;
                default:
                    if ( value <= 0xFF )
                        snprintf( buf, sizeof(buf), "\\x%02lX", value );
                    else if ( value <= 0xFFFF )
                        snprintf( buf, sizeof(buf), "\\u%04lX", value );
                    else
                        snprintf( buf, sizeof(buf), "\\U%08lX", value );
                    ps_put( e, buf, strlen( buf ) );
                    break;
            }
            spaces = 0;
        }
        else if ( c == ' ' )
        {
            if ( allow_breaks && !spaces && e->column > e->best_width &&
                 p != str && p + 1 != end )
            {
                ps_indent( e, indent );
                if ( PS_IS_SPACE(p + 1, end) )
                {
                    ps_put( e, "\\", 1 );
                }
            }
            else
            {
                ps_put( e, p, w );
            }
            spaces = 1;
        }
        else
        {
            ps_put( e, p, w );
            spaces = 0;
        }
        p += w;
    }
    ps_indicator( e, "\"", 0, 0, 0 );
    e->whitespace = 0;
    e->indention = 0;
}

/* the indentation and chomping indicators */
static void
ps_write_block_hints( SyckEmitter *e, const char *str, long len )
{
    const char *end = str + len, *first = str;
    /* the first line with content sets the indentation, it needs the
       indicator with a leading space only */
    while ( first < end && ps_is_break( first, end ) )
    {
        first += ps_width( first, end );
    }
    if ( PS_IS_SPACE(first, end) )
    {
        char hint[2] = { (char)( '0' + e->indent ), '\0' };
        ps_indicator( e, hint, 0, 0, 0 );
    }
    if ( len == 0 )
    {
        ps_indicator( e, "-", 0, 0, 0 );
    }
    else
    {
        /* the last character, and the one before */
        const char *last = end - 1, *prev;
        while ( last > str && ( (unsigned char)*last & 0xC0 ) == 0x80 ) last--;
        if ( !ps_is_break( last, end ) )
        {
            ps_indicator( e, "-", 0, 0, 0 );
        }
        else if ( last == str )
        {
            ps_indicator( e, "+", 0, 0, 0 );
        }
        else
        {
            prev = last - 1;
            while ( prev > str && ( (unsigned char)*prev & 0xC0 ) == 0x80 ) prev--;
            if ( ps_is_break( prev, end ) )
            {
                ps_indicator( e, "+", 0, 0, 0 );
            }
        }
    }
}

static void
ps_write_literal( SyckEmitter *e, int indent, const char *str, long len )
{
    const char *p = str, *end = str + len;
    int breaks = 1;

    ps_indicator( e, "|", 1, 0, 0 );
    ps_write_block_hints( e, str, len );
    ps_break( e );
    e->indention = 1;
    e->whitespace = 1;
    while ( p < end )
    {
        const int w = ps_width( p, end );
        if ( ps_is_break( p, end ) )
        {
            ps_write_break( e, p, w );
            e->indention = 1;
            breaks = 1;
        }
        else
        {
            if ( breaks )
            {
                ps_indent( e, indent );
            }
            ps_put( e, p, w );
            e->indention = 0;
            breaks = 0;
        }
        p += w;
    }
}

static void
ps_write_folded( SyckEmitter *e, int indent, const char *str, long len )
{
    const char *p = str, *end = str + len;
    int breaks = 1, leading_spaces = 1;

    ps_indicator( e, ">", 1, 0, 0 );
    ps_write_block_hints( e, str, len );
    ps_break( e );
    e->indention = 1;
    e->whitespace = 1;
    while ( p < end )
    {
        const int w = ps_width( p, end );
        if ( ps_is_break( p, end ) )
        {
            if ( !breaks && !leading_spaces && *p == '\n' )
            {
                const char *k = p;
                while ( k < end && ps_is_break( k, end ) )
                {
                    k += ps_width( k, end );
                }
                if ( !ps_is_blankz( k, end ) )
                {
                    ps_break( e );
                }
            }
            ps_write_break( e, p, w );
            e->indention = 1;
            breaks = 1;
        }
        else
        {
            if ( breaks )
            {
                ps_indent( e, indent );
                leading_spaces = PS_IS_BLANK(p, end);
            }
            if ( !breaks && PS_IS_SPACE(p, end) && !PS_IS_SPACE(p + 1, end) &&
                 e->column > e->best_width )
            {
                ps_indent( e, indent );
            }
            else
            {
                ps_put( e, p, w );
            }
            e->indention = 0;
            breaks = 0;
        }
        p += w;
    }
}

static void
ps_emit_scalar( SyckEmitter *e, const char *tag, enum scalar_style style,
                const char *str, long len )
{
    SyckLevel *lvl = syck_emitter_current_level( e );
    SyckLevel *parent = syck_emitter_parent_level( e );
    const int key = PS_KEY(e, parent);
    const enum scalar_style orig_style = style;
    int simple_key = 0;
    int indent = lvl->spaces < 0 ? e->indent : lvl->spaces + e->indent;
    struct ps_scalar a;

    ps_analyze_scalar( &a, str, len );
    lvl->tag = tag;
    if ( key )
    {
        long length = len;
        if ( lvl->anchor ) length += strlen( lvl->anchor );
        if ( lvl->tag ) length += strlen( lvl->tag );
        simple_key = ( !a.multiline && length <= 128 );
        if ( simple_key )
        {
            parent->status = syck_lvl_map;
        }
        else
        {
            parent->status = syck_lvl_mapx;
            ps_indicator( e, "?", 1, 0, 1 );
        }
    }

    /* the style, as far as it is allowed */
    if ( style == scalar_none )
    {
        style = scalar_plain;
    }
    if ( simple_key && a.multiline )
    {
        style = scalar_2quote;
    }
    if ( style == scalar_plain )
    {
        if ( !a.block_plain_allowed || ( len == 0 && simple_key ) )
        {
            style = scalar_1quote;
        }
    }
    if ( style == scalar_1quote )
    {
        if ( !a.single_quoted_allowed )
        {
            style = scalar_2quote;
        }
    }
    if ( style == scalar_literal || style == scalar_fold )
    {
        if ( !a.block_allowed || simple_key )
        {
            style = scalar_2quote;
        }
    }

    /* an empty plain key is not written, with a space after its properties */
    if ( simple_key && len == 0 && style == scalar_1quote &&
         ( orig_style == scalar_plain || orig_style == scalar_none ) )
    {
        const int props = ( lvl->anchor != NULL || lvl->tag != NULL );
        ps_properties( e, lvl );
        if ( props )
        {
            ps_put( e, " ", 1 );
        }
        return;
    }
    ps_properties( e, lvl );
    switch ( style )
    {
        case scalar_1quote:
            ps_write_single_quoted( e, indent, str, len, !simple_key );
            break;
        case scalar_literal:
            ps_write_literal( e, indent, str, len );
            break;
        case scalar_fold:
            ps_write_folded( e, indent, str, len );
            break;
        case scalar_plain:
            ps_write_plain( e, indent, str, len, !simple_key );
            break;
        case scalar_none:
        case scalar_2quote:
        case scalar_2quote_1:
        default:
            ps_write_double_quoted( e, indent, str, len, !simple_key );
            break;
    }
}

/* Start a block collection with its first item, an empty one is in flow style */
static void
ps_start_collection( SyckEmitter *e, SyckLevel *lvl )
{
    SyckLevel *parent = lvl - 1;
    const int root = ( lvl == &e->levels[1] );
    if ( !root && PS_IN_MAP(parent) && parent->ncount % 2 == 1 )
    {
        /* never a simple key */
        parent->status = syck_lvl_mapx;
        ps_indicator( e, "?", 1, 0, 1 );
    }
    ps_properties( e, lvl );
    if ( parent->spaces < 0 )
    {
        lvl->spaces = 0;
    }
    else if ( lvl->status == syck_lvl_seq && !root && PS_IN_MAP(parent) && !e->indention )
    {
        /* not indented in a mapping */
        lvl->spaces = parent->spaces;
    }
    else
    {
        lvl->spaces = parent->spaces + e->indent;
    }
}

static void
ps_emit_item( SyckEmitter *e, st_data_t n )
{
    SyckLevel *lvl = syck_emitter_current_level( e );

    if ( lvl->ncount == 0 )
    {
        ps_start_collection( e, lvl );
    }
    if ( lvl->status == syck_lvl_seq )
    {
        ps_indent( e, lvl->spaces );
        ps_indicator( e, "-", 1, 0, 1 );
    }
    else if ( lvl->ncount % 2 == 0 )
    {
        ps_indent( e, lvl->spaces );
        lvl->status = syck_lvl_map;
    }
    else if ( lvl->status == syck_lvl_map )
    {
        ps_indicator( e, ":", 0, 0, 0 );
    }
    else
    {
        ps_indent( e, lvl->spaces );
        ps_indicator( e, ":", 1, 0, 1 );
    }
    lvl->ncount++;
    syck_emit( e, n );
    /* the level might be reallocated */
    lvl = syck_emitter_current_level( e );
    if ( lvl->status == syck_lvl_mapx && lvl->ncount % 2 == 0 )
    {
        lvl->status = syck_lvl_map;
    }
}

static void
ps_emit_end( SyckEmitter *e )
{
    SyckLevel *lvl = syck_emitter_current_level( e );
    SyckLevel *parent;
    if ( e->lvl_idx < 2 || ( lvl->status != syck_lvl_seq && !PS_IN_MAP(lvl) ) )
    {
        return;
    }
    parent = syck_emitter_parent_level( e );
    if ( lvl->ncount == 0 )
    {
        if ( PS_KEY(e, parent) )
        {
            parent->status = syck_lvl_map;
        }
        ps_properties( e, lvl );
        ps_indicator( e, lvl->status == syck_lvl_seq ? "[" : "{", 1, 1, 0 );
        ps_indicator( e, lvl->status == syck_lvl_seq ? "]" : "}", 0, 0, 0 );
    }
}

static void
ps_emit( SyckEmitter *e, st_data_t n )
{
    SyckLevel *parent = syck_emitter_current_level( e );
    const int root = ( e->lvl_idx == 1 );

    if ( root )
    {
        /* only the first document, or one after a ... may start without the --- */
        if ( ( e->doctype & syck_doctype_start ) || e->docs > 0 )
        {
            ps_indent( e, 0 );
            ps_indicator( e, "---", 1, 0, 0 );
        }
    }
    syck_emitter_add_level( e, parent->spaces, syck_lvl_open );
    (e->emitter_handler)( e, n );
    syck_emitter_pop_level( e );
    if ( root )
    {
        ps_indent( e, 0 );
        if ( e->doctype & syck_doctype_end )
        {
            ps_indicator( e, "...", 1, 0, 0 );
            ps_indent( e, 0 );
            /* the next document may start without the --- again */
            e->docs = 0;
        }
        else
        {
            e->docs++;
        }
    }
}

/*
 * The anchor of the node, before the node. With preserve_style only.
 */
void
syck_emit_anchor( SyckEmitter *e, const char *name )
{
    SyckLevel *lvl = syck_emitter_current_level( e );
    if ( e->preserve_style )
    {
        lvl->anchor = name;
    }
    else
    {
        syck_emitter_write( e, "&", 1 );
        syck_emitter_write( e, name, strlen( name ) );
        syck_emitter_write( e, " ", 1 );
        lvl->anctag = 1;
    }
}

/*
 * An alias to the anchor, instead of the node.
 */
void
syck_emit_alias( SyckEmitter *e, const char *name )
{
    if ( e->preserve_style )
    {
        SyckLevel *parent = syck_emitter_parent_level( e );
        const int key = PS_KEY(e, parent);
        if ( key )
        {
            parent->status = syck_lvl_map;
        }
        ps_indicator( e, "*", 1, 0, 0 );
        ps_put( e, name, strlen( name ) );
        e->whitespace = 0;
        e->indention = 0;
        /* the colon would be a part of the name */
        if ( key )
        {
            ps_put( e, " ", 1 );
        }
    }
    else
    {
        syck_emitter_write( e, "*", 1 );
        syck_emitter_write( e, name, strlen( name ) );
    }
}

/*
 * Start emitting from the given node, check for anchoring and then
 * issue the callback to the emitter handler.
 */
void
syck_emit( SyckEmitter *e, st_data_t n )
{
    SYMID oid;
    char *anchor_name = NULL;
    int indent = 0;
    SyckLevel *parent;
    SyckLevel *lvl = syck_emitter_current_level( e );

    if ( e->preserve_style )
    {
        ps_emit( e, n );
        return;
    }

    /*
     * Determine headers.
     */
    if ( e->stage == doc_open && ( e->headless == 0 || e->use_header == 1 ) )
    {
        int use_version = e->version_major || e->version_minor;
        if (e->version_major == 1 && e->version_minor == 2)
            use_version = 0;
        if ( use_version )
        {
            char header[64] = {0};
            // if (emitter->doctype
            snprintf( header, sizeof(header)-1,
                      "--- %%YAML %d.%d ", e->version_major, e->version_minor );
            syck_emitter_write( e, header, strlen( header ) );
        }
        else
        {
            syck_emitter_write( e, "--- ", 4 );
        }
        e->stage = doc_processing;
    }

    /* Add new level */
    if ( lvl->spaces >= 0 ) {
        indent = lvl->spaces + e->indent;
    }
    syck_emitter_add_level( e, indent, syck_lvl_open );
    parent = lvl;
    lvl = syck_emitter_current_level( e );

    /* Look for anchor */
    if ( e->anchors &&
        st_lookup( e->markers, n, (void *)&oid ) &&
        st_lookup( e->anchors, (st_data_t)oid, (void *)&anchor_name ) )
    {
        if ( !e->anchored )
        {
            e->anchored = st_init_numtable();
        }
        assert(e->anchored);
        assert(anchor_name);

        if ( ! st_lookup( e->anchored, (st_data_t)anchor_name, 0UL ) )
        {
            char *an = S_ALLOC_N( char, strlen( anchor_name ) + 3 );
            sprintf( an, "&%s ", anchor_name );

            /* Complex key */
            if ( parent->status == syck_lvl_map && parent->ncount % 2 == 1) {
                syck_emitter_write( e, "? ", 2 );
                parent->status = syck_lvl_mapx;
            }

            syck_emitter_write( e, an, strlen( anchor_name ) + 2 );
            S_FREE( an );

            st_insert( e->anchored, (st_data_t)anchor_name, 0UL ); // was 1
            lvl->anctag = 1;
        }
        else
        {
            char *an = S_ALLOC_N( char, strlen( anchor_name ) + 2 );
            sprintf( an, "*%s", anchor_name );
            syck_emitter_write( e, an, strlen( anchor_name ) + 1 );
            S_FREE( an );

            goto end_emit;
        }
    }

    (e->emitter_handler)( e, n );

    /* Pop the level */
end_emit:
    syck_emitter_pop_level( e );
    if ( e->lvl_idx == 1 ) {
        syck_emitter_write( e, "\n", 1 );
        e->headless = 0;
        e->stage = doc_open;
    }
}

/* The YAML version to emit: of the %YAML directive, or the default */
static int
emitter_version_ge( const SyckEmitter *e, int major, int minor )
{
    const int has = e->version_major || e->version_minor;
    const int ma = has ? e->version_major : e->default_major;
    const int mi = has ? e->version_minor : e->default_minor;
    return ma > major || ( ma == major && mi >= minor );
}

/*
 * Determine what tag needs to be written, based on the taguri of the node
 * and the implicit tag which would be assigned to this node.  If a tag is
 * required, write the tag.
 */
void syck_emit_tag( SyckEmitter *e, const char *tag, const char *ignore )
{
    SyckLevel *lvl;
    if ( tag == NULL ) return;
    if ( ignore != NULL && syck_tagcmp( tag, ignore ) == 0 && e->explicit_typing == 0 ) return;
    lvl = syck_emitter_current_level( e );

    /* implicit */
    if ( strlen( tag ) == 0 ) {
        syck_emitter_write( e, "! ", 2 );

    /* Since YAML 1.1 "!!" is the yaml.org type, "!" a local one, and other
       domains are verbatim */
    } else if ( emitter_version_ge( e, 1, 1 ) &&
                ( strncmp( tag, "tag:", 4 ) == 0 || strncmp( tag, "x-private:", 10 ) == 0 ) ) {
        static const char yaml_prefix[] = "tag:" YAML_DOMAIN ":";
        if ( strncmp( tag, yaml_prefix, sizeof(yaml_prefix) - 1 ) == 0 ) {
            syck_emitter_write( e, "!!", 2 );
            syck_emitter_write( e, tag + sizeof(yaml_prefix) - 1, strlen( tag ) - ( sizeof(yaml_prefix) - 1 ) );
        } else if ( *tag == 'x' ) {
            syck_emitter_write( e, "!", 1 );
            syck_emitter_write( e, tag + 10, strlen( tag ) - 10 );
        } else {
            syck_emitter_write( e, "!<", 2 );
            syck_emitter_write( e, tag, strlen( tag ) );
            syck_emitter_write( e, ">", 1 );
        }
        syck_emitter_write( e, " ", 1 );

    /* global types */
    } else if ( strncmp( tag, "tag:", 4 ) == 0 ) {
        int taglen = strlen( tag );
        syck_emitter_write( e, "!", 1 );
        if ( strncmp( tag + 4, YAML_DOMAIN, strlen( YAML_DOMAIN ) ) == 0 ) {
            int skip = 4 + strlen( YAML_DOMAIN ) + 1;
            syck_emitter_write( e, tag + skip, taglen - skip );
        } else {
            const char *subd = tag + 4;
            while ( *subd != ':' && *subd != '\0' ) subd++;
            if ( *subd == ':' ) {
                if ( subd - tag > (long)( strlen( YAML_DOMAIN ) + 5 ) &&
                     strncmp( subd - strlen( YAML_DOMAIN ), YAML_DOMAIN, strlen( YAML_DOMAIN ) ) == 0 ) {
                    syck_emitter_write( e, tag + 4, subd - strlen( YAML_DOMAIN ) - ( tag + 4 ) - 1 );
                    syck_emitter_write( e, "/", 1 );
                    syck_emitter_write( e, subd + 1, ( tag + taglen ) - ( subd + 1 ) );
                } else {
                    syck_emitter_write( e, tag + 4, subd - ( tag + 4 ) );
                    syck_emitter_write( e, "/", 1 );
                    syck_emitter_write( e, subd + 1, ( tag + taglen ) - ( subd + 1 ) );
                }
            } else {
                /* TODO: Invalid tag (no colon after domain) */
                return;
            }
        }
        syck_emitter_write( e, " ", 1 );

    /* global tag shorthand for builtin types: !!str is tag:yaml.org,2002:str.
       abbrevate it to !str */
    } else if ( strncmp( tag, "!!", 2 ) == 0 &&
                ((strncmp( &tag[2], "str", 3 ) == 0) ||
                 (strncmp( &tag[2], "int", 3 ) == 0) ||
                 (strncmp( &tag[2], "seq", 3 ) == 0) ||
                 (strncmp( &tag[2], "map", 3 ) == 0) ||
                 (strncmp( &tag[2], "bool", 4 ) == 0) ||
                 (strncmp( &tag[2], "null", 4 ) == 0) ||
                 (strncmp( &tag[2], "float", 5 ) == 0)) )
   {
        int taglen = strlen( tag );
        syck_emitter_write( e, "!", 1 );
        syck_emitter_write( e, &tag[1], taglen - 1 );
        syck_emitter_write( e, " ", 1 );
    /* private types */
    } else if ( strncmp( tag, "x-private:", 10 ) == 0 ) {
        syck_emitter_write( e, "!!", 2 );
        syck_emitter_write( e, tag + 10, strlen( tag ) - 10 );
        syck_emitter_write( e, " ", 1 );
    }
    lvl->anctag = 1;
}

/*
 * Emit a newline and an appropriately spaced indent.
 */
void syck_emit_indent( SyckEmitter *e )
{
    int i;
    SyckLevel *lvl = syck_emitter_current_level( e );
    if ( e->bufpos == 0 && ( e->marker - e->buffer ) == 0 ) return;
    if ( lvl->spaces >= 0 ) {
        // FIXME: should not allocate. rather loop
        char *spcs = S_ALLOC_N( char, lvl->spaces + 2 );
        /* chop ": " to ":" when we add a newline */
        if ((lvl->status == syck_lvl_map || lvl->status == syck_lvl_seq) &&
            e->marker - e->buffer > 1 &&
            e->marker[-2] == ':' && e->marker[-1] == ' ') {
            e->marker--;
        }
        spcs[0] = '\n'; spcs[lvl->spaces + 1] = '\0';
        for ( i = 0; i < lvl->spaces; i++ ) spcs[i+1] = ' ';
        syck_emitter_write( e, spcs, lvl->spaces + 1 );
        S_FREE( spcs );
    }
}

/* Clear the scan */
#define SCAN_NONE       0
/* All printable characters? */
#define SCAN_NONPRINT   1
/* Any indented lines? */
#define SCAN_INDENTED   2
/* Larger than the requested width? */
#define SCAN_WIDE       4
/* Opens or closes with whitespace? */
#define SCAN_WHITEEDGE  8
/* Contains a newline */
#define SCAN_NEWLINE    16
/* Contains a single quote */
#define SCAN_SINGLEQ    32
/* Contains a double quote */
#define SCAN_DOUBLEQ    64
/* Starts with a token */
#define SCAN_INDIC_S    128
/* Contains a flow indicator */
#define SCAN_INDIC_C    256
/* Ends without newlines */
#define SCAN_NONL_E     512
/* Ends with many newlines */
#define SCAN_MANYNL_E   1024
/* Contains flow map indicators */
#define SCAN_FLOWMAP    2048
/* Contains flow seq indicators */
#define SCAN_FLOWSEQ    4096
/* Contains a valid doc separator */
#define SCAN_DOCSEP     8192

/*
 * Basic printable test for LATIN-1 characters.
 */
int
syck_scan_scalar( int req_width, const char *cursor, long len )
{
    long i = 0, start = 0;
    int flags = SCAN_NONE;
    const unsigned char ch = (const unsigned char)cursor[0];

    if ( len < 1 )  return flags;

    /* c-indicators from the spec */
    if ( ch == '[' || ch == ']' ||
         ch == '{' || ch == '}' ||
         ch == '!' || ch == '*' ||
         ch == '&' || ch == '|' ||
         ch == '>' || ch == '\'' ||
         ch == '"' || ch == '#' ||
         ch == '%' || ch == '@' ||
         ch == '`'
#ifdef PERL
        // TODO perl has '&' and '^' also
         || cursor[0] == '&' || cursor[0] == '^'
#endif
         ) {
            flags |= SCAN_INDIC_S;
    }
    if ( ( ch == '-' || ch == ':' ||
           ch == '?' || ch == ',' ) &&
           ( len == 1 || cursor[1] == ' ' || cursor[1] == '\n'
#ifdef PERL
              || cursor[1] == '\r'
#endif
             ) )
    {
            flags |= SCAN_INDIC_S;
    }

    /* looks like a document end marker */
    if ( len >= 3 && strncmp( cursor, "...", 3 ) == 0 &&
         ( len == 3 || cursor[3] == ' ' || cursor[3] == '\t' || cursor[3] == '\n' ) )
    {
        flags |= SCAN_INDIC_S;
    }

    /* whitespace edges */
    if ( cursor[len-1] != '\n' ) {
        flags |= SCAN_NONL_E;
    } else if ( len > 1 && cursor[len-2] == '\n' ) {
        flags |= SCAN_MANYNL_E;
    }
    if (
        ( len > 0 && ( ch == ' ' || ch == '\t' ) ) ||
        ( len > 1 && ( cursor[len-1] == ' ' || cursor[len-1] == '\t' ) )
    ) {
        flags |= SCAN_WHITEEDGE;
    }
    /* A first line with more indentation than the others, after empty lines,
       cannot be a block scalar without an indentation indicator. Nor can
       only newlines. [ruby-core:23006] */
    for ( i = 0; i < len && ( cursor[i] == '\n' || cursor[i] == '\r' ); i++ )
        ;
    if ( i > 0 && ( i == len || cursor[i] == ' ' || cursor[i] == '\t' ) ) {
        flags |= SCAN_WHITEEDGE;
    }

    /* opening doc sep */
    if ( len >= 3 && strncmp( cursor, "---", 3 ) == 0 )
        flags |= SCAN_DOCSEP;

    /* scan string */
    for ( i = 0; i < len; i++ ) {
        const unsigned char ch0 = cursor[i];
        const unsigned char ch1 = cursor[i+1];

        if ( ! ( ch0 == 0x09 || ch0 == 0x0A || ch0 == 0x0D ||
#ifdef PERL
                 ch0 >= 0x80 || /* utf8 */
#endif
                 ( ch0 >= 0x20 && ch0 <= 0x7E )) )
        {
            flags |= SCAN_NONPRINT;
        }
        else if ( ch0 == '\n' ) {
            flags |= SCAN_NEWLINE;
            if ( len - i >= 3 && strncmp( &cursor[i+1], "---", 3 ) == 0 )
                flags |= SCAN_DOCSEP;
            if ( ch1 == ' ' || ch1 == '\t' )
                flags |= SCAN_INDENTED;
            if ( req_width > 0 && i - start > req_width )
                flags |= SCAN_WIDE;
            start = i;
        }
        else if ( ch0 == '\'' )
        {
            flags |= SCAN_SINGLEQ;
        }
        else if ( ch0 == '"' )
        {
            flags |= SCAN_DOUBLEQ;
        }
        else if ( ch0 == ']' )
        {
            flags |= SCAN_FLOWSEQ;
        }
        else if ( ch0 == '}' )
        {
            flags |= SCAN_FLOWMAP;
        }
        /* remember, if plain collections get implemented, to add nb-plain-flow-char */
        else if ( ( ch0 == ' ' && ch1 == '#' ) ||
                  ( ch0 == ':' && ( ch1 == ' ' || ch1 == '\n' || i == len - 1 ) ) )
        {
            flags |= SCAN_INDIC_C;
        }
        else if ( ch0 == ',' && ( ch1 == ' ' || ch1 == '\n' || i == len - 1 ) )
        {
            flags |= SCAN_FLOWMAP;
            flags |= SCAN_FLOWSEQ;
        }
    }

    /* DPRINTF((stderr, "SCALAR: %s\nFLAGS: %d\n", cursor, flags )); */
    return flags;
}
/*
 * All scalars should be emitted through this function, which determines an appropriate style,
 * tag and indent.
 */
void syck_emit_scalar( SyckEmitter *e, const char *tag, enum scalar_style force_style, int force_indent, int force_width, char keep_nl, const char *str, long len )
{
    enum scalar_style favor_style = scalar_literal;
    SyckLevel *parent = syck_emitter_parent_level( e );
    SyckLevel *lvl = syck_emitter_current_level( e );
    int scan = 0;
    char *implicit;
#ifdef PERL
    const char *match;
#endif

    if ( str == NULL ) str = "";

    if ( e->preserve_style )
    {
        ps_emit_scalar( e, tag, force_style, str, len );
        return;
    }

    /* No empty nulls as map keys */
    if ( len == 0 && ( parent->status == syck_lvl_map || parent->status == syck_lvl_imap ) && 
         parent->ncount % 2 == 1 && syck_tagcmp( tag, "tag:yaml.org,2002:null" ) == 0 ) 
    {
        str = "~";
        len = 1;
    }

    scan = syck_scan_scalar( force_width, str, len );
    if ( e->version_major || e->version_minor )
    {
        implicit = (char *)syck_match_implicit_version( str, len, e->version_major, e->version_minor );
    }
    else
    {
        implicit = (char *)syck_match_implicit_version( str, len, e->default_major, e->default_minor );
    }

#ifdef PERL
    match = implicit;
#endif
    /* quote strings which default to implicits */
    implicit = syck_taguri( YAML_DOMAIN, implicit, strlen( implicit ) );
#ifdef PERL
    /* YAML.pm compat: the short perl tags, single quotes for bools and
       nulls, and no complex keys */
    if ( ( strncmp( match, "bool", 4 ) == 0 || strncmp( match, "null", 4 ) == 0 ) &&
         force_style != scalar_plain && len > 0 ) {
        force_style = (force_style == scalar_2quote) ? scalar_2quote : scalar_1quote;
    } else {
        syck_emit_tag( e, tag, match );
    }
#else
    if ( syck_tagcmp( tag, implicit ) != 0 && syck_tagcmp( tag, "tag:yaml.org,2002:str" ) == 0 ) {
        force_style = scalar_2quote;
    } else {
        /* complex key */
        if ( parent->status == syck_lvl_map && parent->ncount % 2 == 1 &&
             ( !( tag == NULL || 
             ( implicit != NULL && syck_tagcmp( tag, implicit ) == 0 && e->explicit_typing == 0 ) ) ) ) 
        {
            syck_emitter_write( e, "? ", 2 );
            parent->status = syck_lvl_mapx;
        }
        syck_emit_tag( e, tag, implicit );
    }
#endif
    S_FREE( implicit );

    /* if still arbitrary, sniff a good block style. */
    if ( force_style == scalar_none ) {
        if ( scan & SCAN_NEWLINE ) {
            force_style = scalar_literal;
        } else {
            force_style = scalar_plain;
        }
    }

    if ( e->style == scalar_fold ) {
        favor_style = scalar_fold;
    }

    /* Determine block style */
    if ( scan & SCAN_NONPRINT ) {
        force_style = scalar_2quote;
#ifdef PERL
    } else if ( force_style != scalar_1quote && force_style != scalar_2quote_1 && ( scan & SCAN_WHITEEDGE ) ) {
#else
    } else if ( scan & SCAN_WHITEEDGE ) {
#endif
        force_style = scalar_2quote;
    } else if ( force_style != scalar_fold && ( scan & SCAN_INDENTED ) ) {
        force_style = scalar_literal;
    } else if ( force_style == scalar_plain && ( scan & SCAN_NEWLINE ) ) {
        force_style = favor_style;
    } else if ( force_style == scalar_plain && parent->status == syck_lvl_iseq && ( scan & SCAN_FLOWSEQ ) ) {
        force_style = scalar_2quote;
    } else if ( force_style == scalar_plain && parent->status == syck_lvl_imap && ( scan & SCAN_FLOWMAP ) ) {
        force_style = scalar_2quote;
    /* } else if ( force_style == scalar_fold && ( ! ( scan & SCAN_WIDE ) ) ) {
        force_style = scalar_literal; */
    } else if ( force_style == scalar_plain && ( scan & SCAN_INDIC_S || scan & SCAN_INDIC_C ) ) {
        if ( scan & SCAN_NEWLINE ) {
            force_style = favor_style;
        } else {
            force_style = scalar_2quote;
        }
    }

    if ( force_indent > 0 ) {
        lvl->spaces = parent->spaces + force_indent;
    } else if ( scan & SCAN_DOCSEP ) {
        lvl->spaces = parent->spaces + e->indent;
    }

    /* For now, all ambiguous keys are going to be double-quoted */
    if ( ( parent->status == syck_lvl_map || parent->status == syck_lvl_mapx ) && parent->ncount % 2 == 1 ) {
        if ( force_style != scalar_plain ) {
            force_style = scalar_2quote;
        }
    }

    /* If the parent is an inline, double quote anything complex */
    if ( parent->status == syck_lvl_imap || parent->status == syck_lvl_iseq ) {
        if ( force_style != scalar_plain && force_style != scalar_1quote && force_style != scalar_2quote_1 ) {
            force_style = scalar_2quote;
        }
    }

    /* Fix the ending newlines */
    if ( scan & SCAN_NONL_E ) {
        keep_nl = NL_CHOMP;
    } else if ( scan & SCAN_MANYNL_E ) {
        keep_nl = NL_KEEP;
    }

#ifdef PERL
    /* A key/value like C<foo: :bar> will be interpreted as ":bar" by Perl, but
     * Ruby will treat it as the symbol :bar. For compatability with Ruby emit
     * these with quotes.
     */
    if ( force_style == scalar_plain && strncmp( match, "str", 4 ) == 0 && str[0] == ':' ) {
        force_style = scalar_literal;
    }
#endif

    /* Write the text node */
    switch ( force_style )
    {
        case scalar_1quote:
            syck_emit_1quoted( e, force_width, str, len );
        break;

        case scalar_none:
        case scalar_2quote:
            syck_emit_2quoted( e, force_width, str, len );
        break;

        case scalar_fold:
            syck_emit_folded( e, force_width, keep_nl, str, len );
        break;

        case scalar_2quote_1:
            syck_emit_2quoted_1( e, force_width, str, len );
        break;

        case scalar_literal:
#ifdef PERL
            syck_emit_2quoted( e, force_width, str, len );
#else
            syck_emit_literal( e, keep_nl, str, len );
#endif
        break;

        case scalar_plain:
            syck_emitter_write( e, str, len );
        break;

        default:
            fprintf(stderr, "Illegal force_style %u ignored\n", force_style);
        break;
    }

    if ( parent->status == syck_lvl_mapx )
    {
        syck_emitter_write( e, "\n", 1 );
    }
}

void
syck_emitter_escape( SyckEmitter *e, const unsigned char *src, long len )
{
    int i;
    for( i = 0; i < len; i++ )
    {
#ifdef PERL
        /* scalar_fold is overloaded to mean utf8, which is not escaped */
        if( (e->style == scalar_fold)
                ? ((src[i] < 0x20) && (0 < src[i]))
                : ((src[i] < 0x20) || (0x7E < src[i])) )
#else
        if( (src[i] < 0x20) || (0x7E < src[i]) )
#endif
        {
            syck_emitter_write( e, "\\", 1 );
            if( '\0' == src[i] )
                syck_emitter_write( e, "0", 1 );
            else
            {
                syck_emitter_write( e, "x", 1 );
                syck_emitter_write( e, (char *)hex_table + ((src[i] & 0xF0) >> 4), 1 );
                syck_emitter_write( e, (char *)hex_table + (src[i] & 0x0F), 1 );
            }
        }
        else
        {
            syck_emitter_write( e, (char*)&src[i], 1 );
            if( '\\' == src[i] )
                syck_emitter_write( e, "\\", 1 );
        }
    }
}

/*
 * Outputs a single-quoted block.
 */
void syck_emit_1quoted( SyckEmitter *e, int width, const char *str, long len )
{
    char do_indent = 0;
    const char *mark = str;
    const char *start = str;
    const char *end = str;
    syck_emitter_write( e, "'", 1 );
#ifdef PERL
    /* YAML.pm compat: no folding */
    UNUSED(width);
    UNUSED(do_indent);
    UNUSED(end);
    while ( mark < str + len ) {
        switch ( *mark ) {
            case '\'':  syck_emitter_write( e, "''", 2 ); break;

            case '\n':
                if ( *start != '\n' || start == str ) {
                    syck_emitter_write( e, "\n\n", 2 );
                } else {
                    syck_emitter_write( e, "\n", 1 );
                }
                start = mark + 1;
            break;

            default:
                syck_emitter_write( e, mark, 1 );
            break;
        }
        mark++;
    }
#else
    while ( mark < str + len ) {
        if ( do_indent != 0 ) {
            syck_emit_indent( e );
            do_indent = 0;
        }
        switch ( *mark ) {
            case '\'':  syck_emitter_write( e, "'", 1 ); break;

            case '\n':
                end = mark + 1;
                if ( *start != ' ' && *start != '\n' && *end != '\n' && *end != ' ' ) {
                    syck_emitter_write( e, "\n\n", 2 );
                } else {
                    syck_emitter_write( e, "\n", 1 );
                }
                do_indent = 1;
                start = mark + 1;
            break;

            case ' ':
                if ( width > 0 && *start != ' ' && mark - end > width ) {
                    do_indent = 1;
                    end = mark + 1;
                } else {
                    syck_emitter_write( e, " ", 1 );
                }
            break;

            default:
                syck_emitter_write( e, mark, 1 );
            break;
        }
        mark++;
    }
#endif
    syck_emitter_write( e, "'", 1 );
}

/*
 * Outputs a double-quoted block.
 */
void syck_emit_2quoted( SyckEmitter *e, int width, const char *str, long len )
{
    char do_indent = 0;
    const char *mark = str;
    const char *start = str;
    const char *end = str;
    syck_emitter_write( e, "\"", 1 );
    while ( mark < str + len ) {
        if ( do_indent > 0 ) {
            if ( do_indent == 2 ) {
                syck_emitter_write( e, "\\", 1 );
            }
            syck_emit_indent( e );
            do_indent = 0;
        }
        switch ( *mark ) {

            /* Escape sequences allowed within double quotes. */
            case '"':  syck_emitter_write( e, "\\\"", 2 ); break;
            case '\\': syck_emitter_write( e, "\\\\", 2 ); break;
            case '\0': syck_emitter_write( e, "\\0",  2 ); break;
            case '\a': syck_emitter_write( e, "\\a",  2 ); break;
            case '\b': syck_emitter_write( e, "\\b",  2 ); break;
            case '\f': syck_emitter_write( e, "\\f",  2 ); break;
            case '\r': syck_emitter_write( e, "\\r",  2 ); break;
            case '\t': syck_emitter_write( e, "\\t",  2 ); break;
            case '\v': syck_emitter_write( e, "\\v",  2 ); break;
            case 0x1b: syck_emitter_write( e, "\\e",  2 ); break;

#ifdef PERL
            /* YAML.pm compat: no line continuation */
            case '\n': syck_emitter_write( e, "\\n",  2 ); break;
#else
            case '\n':
                end = mark + 1;
                syck_emitter_write( e, "\\n", 2 );
                do_indent = 2;
                start = mark + 1;
                if ( start < str + len && ( *start == ' ' || *start == '\n' ) ) {
                    do_indent = 0;
                }
            break;
#endif

            case ' ':
                if ( width > 0 && *start != ' ' && mark - end > width ) {
                    do_indent = 1;
                    end = mark + 1;
                } else {
                    syck_emitter_write( e, " ", 1 );
                }
            break;

            default:
                syck_emitter_escape( e, (unsigned char*)mark, 1 );
            break;
        }
        mark++;
    }
    syck_emitter_write( e, "\"", 1 );
}

/*
 * Outputs a double-quoted block, for perl YAML compat
 * different \n handling.
 */
void syck_emit_2quoted_1( SyckEmitter *e, int width, const char *str, long len )
{
    char do_indent = 0;
    const char *mark = str;
    const char *start = str;
    const char *end = str;
    syck_emitter_write( e, "\'", 1 );
    while ( mark < str + len ) {
        if ( do_indent > 0 ) {
            if ( do_indent == 2 ) {
                syck_emitter_write( e, "\\", 1 );
            }
            syck_emit_indent( e );
            do_indent = 0;
        }
        switch ( *mark ) {

            /* Escape sequences allowed within double quotes. */
            case '\'': syck_emitter_write( e, "\\\'", 2 ); break;
            case '\\': syck_emitter_write( e, "\\\\", 2 ); break;
            case '\0': syck_emitter_write( e, "\\0",  2 ); break;
            case '\a': syck_emitter_write( e, "\\a",  2 ); break;
            case '\b': syck_emitter_write( e, "\\b",  2 ); break;
            case '\f': syck_emitter_write( e, "\\f",  2 ); break;
            case '\r': syck_emitter_write( e, "\\r",  2 ); break;
            case '\t': syck_emitter_write( e, "\\t",  2 ); break;
            case '\v': syck_emitter_write( e, "\\v",  2 ); break;
            case 0x1b: syck_emitter_write( e, "\\e",  2 ); break;
            case '\n': syck_emitter_write( e, "\\n",  2 ); break;

            /* XXX - Disabled by Audrey Tang for YAML.pm compat
            case '\n':
                end = mark + 1;
                syck_emitter_write( e, "\\n", 2 );
                do_indent = e->indent;
                start = mark + 1;
                if ( start < str + len && ( *start == ' ' || *start == '\n' ) ) {
                    do_indent = 0;
                }
            break;
            */

            case ' ':
                if ( width > 0 && *start != ' ' && mark - end > width ) {
                    do_indent = 1;
                    end = mark + 1;
                } else {
                    syck_emitter_write( e, " ", 1 );
                }
            break;

            default:
                syck_emitter_escape( e, (const unsigned char *)mark, 1 );
            break;
        }
        mark++;
    }
    syck_emitter_write( e, "\'", 1 );
}

/*
 * Outputs a literal block.
 */
void syck_emit_literal( SyckEmitter *e, char keep_nl, const char *str, long len )
{
    const char *mark = str;
    const char *start = str;
    const char *end = str;
    syck_emitter_write( e, "|", 1 );
    if ( keep_nl == NL_CHOMP ) {
        syck_emitter_write( e, "-", 1 );
    } else if ( keep_nl == NL_KEEP ) {
        syck_emitter_write( e, "+", 1 );
    }
    syck_emit_indent( e );
    while ( mark < str + len ) {
        if ( *mark == '\n' ) {
            end = mark;
            if ( *start != ' ' && *start != '\n' && *end != '\n' && *end != ' ' ) end += 1;
            syck_emitter_write( e, start, end - start );
            if ( mark + 1 == str + len ) {
                if ( keep_nl != NL_KEEP ) syck_emitter_write( e, "\n", 1 );
            } else {
                syck_emit_indent( e );
            }
            start = mark + 1;
        }
        mark++;
    }
    end = str + len;
    if ( start < end ) {
        syck_emitter_write( e, start, end - start );
    }
}

/*
 * Outputs a folded block.
 */
void syck_emit_folded( SyckEmitter *e, int width, char keep_nl, const char *str, long len )
{
    const char *mark = str;
    const char *start = str;
    const char *end = str;
    syck_emitter_write( e, ">", 1 );
    if ( keep_nl == NL_CHOMP ) {
        syck_emitter_write( e, "-", 1 );
    } else if ( keep_nl == NL_KEEP ) {
        syck_emitter_write( e, "+", 1 );
    }
    syck_emit_indent( e );
    if ( width <= 0 ) width = e->best_width;
    while ( mark < str + len ) {
        switch ( *mark ) {
            case '\n':
                syck_emitter_write( e, end, mark - end );
                end = mark + 1;
                if ( *start != ' ' && *start != '\n' && *end != '\n' && *end != ' ' ) {
                    syck_emitter_write( e, "\n", 1 );
                }
                if ( mark + 1 == str + len ) {
                    if ( keep_nl != NL_KEEP ) syck_emitter_write( e, "\n", 1 );
                } else {
                    syck_emit_indent( e );
                }
                start = mark + 1;
            break;

            case ' ':
                if ( *start != ' ' ) {
                    if ( mark - end > width ) {
                        syck_emitter_write( e, end, mark - end );
                        syck_emit_indent( e );
                        end = mark + 1;
                    }
                }
            break;
            default:
                break;
        }
        mark++;
    }
    if ( end < mark ) {
        syck_emitter_write( e, end, mark - end );
    }
}

/*
 * Begins emission of a sequence.
 */
void syck_emit_seq( SyckEmitter *e, const char *tag, enum seq_style style )
{
    SyckLevel *parent = syck_emitter_parent_level( e );
    SyckLevel *lvl = syck_emitter_current_level( e );

    if ( e->preserve_style )
    {
        /* written with the first item */
        lvl->status = syck_lvl_seq;
        lvl->tag = tag;
        return;
    }

    /* complex key
     * There should also be the check "&& style == seq_none",
     * but unfortunately syck cannot parse flow collections as simple keys
     * now, so we will make a complex key.
     * Add the check when syck is able to parse "[]: foo" */
    if ( parent->status == syck_lvl_map && parent->ncount % 2 == 1 ) {
        syck_emitter_write( e, "? ", 2 );
        parent->status = syck_lvl_mapx;
    }

    syck_emit_tag( e, tag, "tag:yaml.org,2002:seq" );
    if ( style == seq_inline || ( parent->status == syck_lvl_imap || parent->status == syck_lvl_iseq ) ) {
        syck_emitter_write( e, "[", 1 );
        lvl->status = syck_lvl_iseq;
    } else {
        lvl->status = syck_lvl_seq;
    }
}

/*
 * Begins emission of a mapping.
 */
void syck_emit_map( SyckEmitter *e, const char *tag, enum map_style style )
{
    SyckLevel *parent = syck_emitter_parent_level( e );
    SyckLevel *lvl = syck_emitter_current_level( e );

    if ( e->preserve_style )
    {
        lvl->status = syck_lvl_map;
        lvl->tag = tag;
        return;
    }

    /* complex key
     * There should also be the check "&& style == map_none",
     * but unfortunately syck cannot parse flow collections as simple keys
     * now, so we will make a complex key.
     * Add the check when syck is able to parse "{}: foo". */
    if ( parent->status == syck_lvl_map && parent->ncount % 2 == 1 ) {
        syck_emitter_write( e, "? ", 2 );
        parent->status = syck_lvl_mapx;
    }

    syck_emit_tag( e, tag, "tag:yaml.org,2002:map" );
    if ( style == map_inline || ( parent->status == syck_lvl_imap || parent->status == syck_lvl_iseq ) ) {
        syck_emitter_write( e, "{", 1 );
        lvl->status = syck_lvl_imap;
    } else {
        lvl->status = syck_lvl_map;
    }
}

/*
 * Handles emitting of a collection item (for both
 * sequences and maps)
 */
void syck_emit_item( SyckEmitter *e, st_data_t n )
{
    SyckLevel *lvl = syck_emitter_current_level( e );
    SyckLevel *parent;

    if ( e->preserve_style )
    {
        ps_emit_item( e, n );
        return;
    }

    switch ( lvl->status )
    {
        case syck_lvl_seq:
        case syck_lvl_seqx:  /* TODO check */
            parent = syck_emitter_parent_level( e );
            /* seq-in-map shortcut */
            if ( parent->status == syck_lvl_mapx && lvl->ncount == 0 ) {
                /* shortcut -- the lvl->anctag check should be unneccesary but
                 * there is a nasty shift/reduce in the parser on this point and
                 * i'm not ready to tickle it. */
                if ( parent->ncount % 2 == 0 && lvl->anctag == 0 ) {
                    lvl->spaces = parent->spaces;
                }
            }
            /* seq-in-seq shortcut */
            else if ( lvl->anctag == 0 && parent->status == syck_lvl_seq && lvl->ncount == 0 ) {
                int spcs = ( lvl->spaces - parent->spaces ) - 2;
                if ( spcs >= 0 ) {
                    int i = 0;
                    for ( i = 0; i < spcs; i++ ) {
                        syck_emitter_write( e, " ", 1 );
                    }
                    syck_emitter_write( e, "- ", 2 );
                    break;
                }
            }
            syck_emit_indent( e );
            syck_emitter_write( e, "- ", 2 );
            break;

        case syck_lvl_iseq:
            if ( lvl->ncount > 0 ) {
                syck_emitter_write( e, ", ", 2 );
            }
            break;

        case syck_lvl_map:
            parent = syck_emitter_parent_level( e );
            /* map-in-seq shortcut */
            if ( lvl->anctag == 0 && parent->status == syck_lvl_seq && lvl->ncount == 0 ) {
                int spcs = ( lvl->spaces - parent->spaces ) - 2;
                if ( spcs >= 0 ) {
                    int i = 0;
                    for ( i = 0; i < spcs; i++ ) {
                        syck_emitter_write( e, " ", 1 );
                    }
                    break;
                }
            }
            if ( lvl->ncount % 2 == 0 ) {
                syck_emit_indent( e );
            } else {
                syck_emitter_write( e, ": ", 2 );
            }
            break;

        case syck_lvl_mapx:
            if ( lvl->ncount % 2 == 0 ) {
                syck_emit_indent( e );
                lvl->status = syck_lvl_map;
            } else {
                int i;
                if ( lvl->spaces > 0 ) {
                    char *spcs = S_ALLOC_N( char, lvl->spaces + 1 );

                    spcs[lvl->spaces] = '\0';
                    for ( i = 0; i < lvl->spaces; i++ ) spcs[i] = ' ';
                    syck_emitter_write( e, spcs, lvl->spaces );
                    S_FREE( spcs );
                }
                syck_emitter_write( e, ": ", 2 );
            }
            break;

        case syck_lvl_imap:
            if ( lvl->ncount > 0 ) {
                if ( lvl->ncount % 2 == 0 ) {
                    syck_emitter_write( e, ", ", 2 );
                } else {
                    syck_emitter_write( e, ": ", 2 );
                }
            }
            break;

        /* TODO check */
        case syck_lvl_header:
        case syck_lvl_doc:
        case syck_lvl_open:
        case syck_lvl_block:
        case syck_lvl_str:
        case syck_lvl_end:
        case syck_lvl_pause:
        case syck_lvl_anctag:
        default:
            break;
    }
    lvl->ncount++;

    syck_emit( e, n );
}

/*
 * Closes emission of a collection.
 */
void syck_emit_end( SyckEmitter *e )
{
    SyckLevel *lvl = syck_emitter_current_level( e );
    SyckLevel *parent = syck_emitter_parent_level( e );

    if ( e->preserve_style )
    {
        ps_emit_end( e );
        return;
    }
    switch ( lvl->status )
    {
        case syck_lvl_seq:
        case syck_lvl_seqx: /* TODO check */
            if ( lvl->ncount == 0 ) {
                syck_emitter_write( e, "[]\n", 3 );
            } else if ( parent->status == syck_lvl_mapx ) {
                syck_emitter_write( e, "\n", 1 );
            }
            break;

        case syck_lvl_iseq:
            syck_emitter_write( e, "]", 1 );
            if ( parent->status == syck_lvl_mapx ) {
                syck_emitter_write( e, "\n", 1 );
            }
            break;

        case syck_lvl_map:
        case syck_lvl_mapx:  /* TODO check */
            if ( lvl->ncount == 0 ) {
                syck_emitter_write( e, "{}\n", 3 );
            } else if ( lvl->ncount % 2 == 1 ) {
                syck_emitter_write( e, ":", 1 );
            } else if ( parent->status == syck_lvl_mapx ) {
                syck_emitter_write( e, "\n", 1 );
            }
            break;

        case syck_lvl_imap:
            syck_emitter_write( e, "}", 1 );
            if ( parent->status == syck_lvl_mapx ) {
                syck_emitter_write( e, "\n", 1 );
            }
            break;

        /* TODO check */
        case syck_lvl_header:
        case syck_lvl_doc:
        case syck_lvl_open:
        case syck_lvl_block:
        case syck_lvl_str:
        case syck_lvl_end:
        case syck_lvl_pause:
        case syck_lvl_anctag:
        default:
            break;
    }
}

void
syck_emitter_permit_duplicate_refs( SyckEmitter *e, int flag )
{
    e->permit_duplicate_refs = flag;
}

/*
 * Fill markers table with emitter nodes in the
 * soon-to-be-emitted tree.
 */
SYMID
syck_emitter_mark_node( SyckEmitter *e, st_data_t n )
{
    SYMID oid = 0;
    char *anchor_name = NULL;

    /*
     * Ensure markers table is initialized.
     */
    if ( e->markers == NULL )
    {
        e->markers = st_init_numtable();
    }
    assert(e->markers != NULL);

    /*
     * Markers table initially marks the string position of the
     * object.  Doesn't yet create an anchor, simply notes the
     * position.
     */
    if ( ! st_lookup( e->markers, n, (void *)&oid ) )
    {
        /*
         * Store all markers
         */
        oid = e->markers->num_entries + 1;
        st_insert( e->markers, n, (st_data_t)oid );
    }
    else
    {
        if ( e->anchors == NULL )
        {
            e->anchors = st_init_numtable();
        }
        assert(e->anchors != NULL);

        if ( ! st_lookup( e->anchors, (st_data_t)oid, (void *)&anchor_name ) )
        {
            int idx = 0;
            size_t sz;
            const char *anc = !e->anchor_format ? DEFAULT_ANCHOR_FORMAT : e->anchor_format;

            /*
             * Second time hitting this object, let's give it an anchor
             */
            idx = e->anchors->num_entries + 1;
            sz = strlen( anc ) + 10;
            anchor_name = S_ALLOC_N( char, sz );
            S_MEMZERO( anchor_name, char, sz );
            /* requires -Wno-format-nonliteral */
            snprintf( anchor_name, sz - 1, anc, idx );
            anchor_name[sz-1] = '\0';

            /*
             * Insert into anchors table
             */
            st_insert( e->anchors, (st_data_t)oid, (st_data_t)anchor_name );
        }
        /* Seen before: 0 stops the caller from marking the node again, which
           would never end with self-recursive structures */
        if ( !e->permit_duplicate_refs )
        {
            return 0;
        }
    }
    return oid;
}

