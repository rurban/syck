/*
 * syck.c
 *
 * $Author: why $
 * $Date: 2005/01/01 02:06:25 $
 *
 * Copyright (C) 2003 why the lucky stiff
 */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>

#include "syck.h"
#include "gram.h"

/*
 * Custom assert
 */
#ifdef DEBUG
__attribute__noreturn__
void syck_assert(const char *file_name, unsigned line_num )
{
    fflush( NULL );
    fprintf( stderr, "\nAssertion failed: %s, line %u\n",
             file_name, line_num );
    fflush( stderr );
    abort();
}
#endif

static
__attribute__unused__
__attribute__noreturn__
void syck_vmefail(size_t size)
{
    fprintf(stderr, "memory alloc (%u bytes) returned NULL.\n", (unsigned)size);
    fflush( stderr );
    exit(EXIT_FAILURE);
}

/*
 * Allocates and copies a string
 */
char *
syck_strndup( const char *buf, long len )
{
    char *new = S_ALLOC_N( char, len + 1 );
    S_MEMZERO( new, char, len + 1 );
    S_MEMCPY( new, buf, char, len );
    return new;
}

/*
 * Default FILE IO function
 */
long
syck_io_file_read( char *buf, SyckIoFile *file, long max_size, long skip )
{
    long len = 0;

    assert(file);

    max_size -= skip;
    len = fread( buf + skip, sizeof( char ), max_size, file->ptr );
    len += skip;
    buf[len] = '\0';

    return len;
}

/*
 * Default string IO function
 */
long
syck_io_str_read( char *buf, SyckIoStr *str, long max_size, long skip )
{
    const char *beg = str ? str->ptr : NULL;
    long len = 0;

    assert(str);
    if ( max_size >= 0 )
    {
        max_size -= skip;
        if ( max_size <= 0 )  max_size = 0;
        else                  str->ptr += max_size;

        if ( str->ptr > str->end )
        {
            str->ptr = str->end;
        }
    }
    else
    {
        /* Use exact string length */
        while ( str->ptr < str->end ) {
            if (*(str->ptr++) == '\n') break;
        }
    }
    if ( beg < str->ptr )
    {
        len = ( str->ptr - beg );
        S_MEMCPY( buf + skip, beg, char, len );
    }
    len += skip;
    buf[len] = '\0';

    return len;
}

static void
syck_parser_reset_levels( SyckParser *p )
{
    while ( p->lvl_idx > 1 )
    {
        syck_parser_pop_level( p );
    }

    if ( p->lvl_idx < 1 )
    {
        p->lvl_idx = 1;
        p->levels[0].spaces = -1;
        p->levels[0].ncount = 0;
        p->levels[0].anctag = 0;
        p->levels[0].domain = syck_strndup( "", 0 );
    }
    p->levels[0].status = syck_lvl_header;
}

static void
syck_parser_reset_cursor( SyckParser *p )
{
    if ( p->buffer == NULL )
    {
        p->buffer = S_ALLOC_N( char, p->bufsize );
        S_MEMZERO( p->buffer, char, p->bufsize );
    }
    p->buffer[0] = '\0';

    p->cursor = NULL;
    p->lineptr = NULL;
    p->linectptr = NULL;
    p->token = NULL;
    p->toktmp = NULL;
    p->marker = NULL;
    p->limit = NULL;

    p->root = 0;
    p->root_on_error = 0;
    p->linect = 0;
    p->eof = 0;
    p->last_token = 0;
    p->force_token = 0;
    /* detect the encoding of the new input */
    if ( p->input_type != syck_bytecode_utf8 )
    {
        p->input_type = syck_yaml_utf8;
    }
}

/*
 * Value to return on a parse error
 */
void
syck_parser_set_root_on_error( SyckParser *p, SYMID roer )
{
    p->root_on_error = roer;
}

/*
 * Allocate the parser
 */
__attribute__malloc__
SyckParser *
syck_new_parser(void)
{
    SyckParser *p;
    p = S_ALLOC( SyckParser );
    S_MEMZERO( p, SyckParser, 1 );
    p->lvl_capa = ALLOC_CT;
    p->levels = S_ALLOC_N( SyckLevel, p->lvl_capa );
    p->input_type = syck_yaml_utf8;
    p->io_type = syck_io_str;
    //p->io.str = NULL;
    //p->syms = NULL;
    //p->anchors = NULL;
    //p->bad_anchors = NULL;
    p->implicit_typing = 1;
    //p->taguri_expansion = 0;
    p->bufsize = SYCK_BUFFERSIZE;
    //p->buffer = NULL;
    //p->lvl_idx = 0;
    //p->version_major = 0;
    //p->version_minor = 0;
    p->default_major = SYCK_YAML_MAJOR;
    p->default_minor = SYCK_YAML_MINOR;
    syck_parser_reset_levels( p );
    return p;
}

int
syck_add_sym( SyckParser *p, void *data )
{
    SYMID id = 0;
    if ( p->syms == NULL )
    {
        p->syms = st_init_numtable();
    }
    assert(p->syms != NULL);
    id = p->syms->num_entries + 1;
    st_insert( p->syms, (st_data_t)id, (st_data_t)data );
    return id;
}

int
syck_lookup_sym( SyckParser *p, SYMID id, char **data )
{
    if ( p->syms == NULL ) return 0;
    return st_lookup( p->syms, (st_data_t)id, (void *)data );
}

#ifdef HAVE_RUBY_ST_H
int
syck_st_free_nodes( st_data_t key, st_data_t record,
                    st_data_t arg )
#else
enum st_retval
syck_st_free_nodes( SHIM(const char *key), void *record,
                    SHIM(void *arg) )
#endif
{
    SyckNode *n = (SyckNode *)record;
    if ( n != NULL && n != (void *)1 )
        syck_free_node( &n );
    return ST_CONTINUE;
}

static void
syck_st_free( SyckParser *p )
{
    DPRINTF ((stderr, "DEBUG %s\n", __FUNCTION__));
    /*
     * Free the anchor tables. We have mult. anchors to the same node
     * in a anchor table->bins->record. Ensure to zero all of them.
     */
    if ( p->anchors != NULL )
    {
        DPRINTF ((stderr, "DEBUG %s free p->anchors nodes %p\n", __FUNCTION__, p->anchors));
        st_foreach( p->anchors, syck_st_free_nodes, 0 );
        DPRINTF ((stderr, "DEBUG %s free p->anchors table %p\n", __FUNCTION__, p->anchors));
        st_free_table( p->anchors );
        p->anchors = NULL;
    }

    if ( p->bad_anchors != NULL )
    {
        DPRINTF ((stderr, "DEBUG %s free p->bad_anchors nodes %p\n", __FUNCTION__, p->bad_anchors));
        st_foreach( p->bad_anchors, syck_st_free_nodes, 0 );
        DPRINTF ((stderr, "DEBUG %s free p->bad_anchors table %p\n", __FUNCTION__, p->bad_anchors));
        st_free_table( p->bad_anchors );
        p->bad_anchors = NULL;
    }

    if ( p->dead_nodes != NULL )
    {
        st_foreach( p->dead_nodes, syck_st_free_nodes, 0 );
        st_free_table( p->dead_nodes );
        p->dead_nodes = NULL;
    }

    /* the %TAG directives are only valid for their document */
    if ( p->tag_directives != NULL )
    {
        int i;
        for ( i = 0; i < p->tag_directives_count * 2; i++ )
        {
            S_FREE( p->tag_directives[i] );
        }
        S_FREE( p->tag_directives );
        p->tag_directives_count = 0;
    }
}

/* The YAML version of the document: of its directive, or the default */
int
syck_parser_version_ge( const SyckParser *p, int major, int minor )
{
    const int has = p->version_major || p->version_minor;
    const int ma = has ? p->version_major : p->default_major;
    const int mi = has ? p->version_minor : p->default_minor;
    return ma > major || ( ma == major && mi >= minor );
}

/* The prefix of a %TAG handle as "!", "!!" or "!name!", or NULL */
const char *
syck_parser_tag_prefix( const SyckParser *p, const char *handle, long hlen )
{
    int i;
    for ( i = 0; i < p->tag_directives_count; i++ )
    {
        const char *h = p->tag_directives[i * 2];
        if ( (long)strlen( h ) == hlen && strncmp( h, handle, hlen ) == 0 )
        {
            return p->tag_directives[i * 2 + 1];
        }
    }
    return NULL;
}

/* A %TAG directive. Returns 0 if the handle is already defined */
int
syck_parser_add_tag_directive( SyckParser *p, const char *handle, long hlen,
                               const char *prefix, long plen )
{
    const int n = p->tag_directives_count;
    if ( syck_parser_tag_prefix( p, handle, hlen ) != NULL )
    {
        return 0;
    }
    S_REALLOC_N( p->tag_directives, char *, ( n + 1 ) * 2 );
    p->tag_directives[n * 2] = syck_strndup( handle, hlen );
    p->tag_directives[n * 2 + 1] = syck_strndup( prefix, plen );
    p->tag_directives_count = n + 1;
    return 1;
}

void
syck_free_parser( SyckParser *p )
{
    DPRINTF ((stderr, "DEBUG %s\n", __FUNCTION__));
    /*
     * Free the adhoc symbol table
     */
    if ( p->syms != NULL )
    {
        DPRINTF ((stderr, "DEBUG Free syms table\n"));
        st_free_table( p->syms );
        p->syms = NULL;
    }

    /*
     * Free tables, levels
     */
    syck_st_free( p );
    syck_parser_reset_levels( p );
    S_FREE( p->levels[0].domain );
    S_FREE( p->levels );

    if ( p->buffer != NULL )
    {
        DPRINTF ((stderr, "DEBUG %s free p->buffer %p\n", __FUNCTION__, p->buffer));
        S_FREE( p->buffer );
    }
    free_any_io( p );
    S_FREE( p );
}

void
syck_parser_handler( SyckParser *p, SyckNodeHandler hdlr )
{
    assert(p);
    p->handler = hdlr;
}

void
syck_parser_implicit_typing( SyckParser *p, int flag )
{
    p->implicit_typing = ( flag == 0 ? 0 : 1 );
}

void
syck_parser_taguri_expansion( SyckParser *p, int flag )
{
    p->taguri_expansion = ( flag == 0 ? 0 : 1 );
}

void
syck_parser_error_handler( SyckParser *p, SyckErrorHandler hdlr )
{
    assert(p);
    p->error_handler = hdlr;
}

void
syck_parser_bad_anchor_handler( SyckParser *p, SyckBadAnchorHandler hdlr )
{
    assert(p);
    p->bad_anchor_handler = hdlr;
}

void
syck_parser_set_input_type( SyckParser *p, enum syck_parser_input input_type )
{
    assert(p);
    p->input_type = input_type;
}

/*
 * The YAML version of documents without a %YAML directive.
 * The default is the latest version 1.2. Set it to 1.1 or 1.0 for the old
 * implicit types: yes, no, on and off as bools, octals without the 0o prefix,
 * ints and floats with base 60 or commas, timestamps, merge and default keys.
 */
void
syck_parser_set_default_version( SyckParser *p, int major, int minor )
{
    assert(p);
    p->default_major = major;
    p->default_minor = minor;
}

void
syck_parser_file( SyckParser *p, FILE *fp, SyckIoFileRead read )
{
    assert(p);
    free_any_io( p );
    syck_parser_reset_cursor( p );
    p->io_type = syck_io_file;
    p->io.file = S_ALLOC( SyckIoFile );
    p->io.file->ptr = fp;
    if ( read != NULL )
    {
        p->io.file->read = read;
    }
    else
    {
        p->io.file->read = syck_io_file_read;
    }
}

void
syck_parser_str( SyckParser *p, char *ptr, long len, SyckIoStrRead read )
{
    assert(p);
    free_any_io( p );
	syck_parser_reset_cursor( p );
    p->io_type = syck_io_str;
    p->io.str = S_ALLOC( SyckIoStr );
    p->io.str->beg = ptr;
    p->io.str->ptr = ptr;
    p->io.str->end = ptr + len;
    if ( read != NULL )
    {
        p->io.str->read = read;
    }
    else
    {
        p->io.str->read = syck_io_str_read;
    }
}

void
syck_parser_str_auto( SyckParser *p, const char *ptr, SyckIoStrRead read )
{
    syck_parser_str( p, (char *)ptr, strlen( ptr ), read );
}

SyckLevel *
syck_parser_current_level( SyckParser *p )
{
    return &p->levels[p->lvl_idx-1];
}

void
syck_parser_pop_level( SyckParser *p )
{
    assert(p);

    /* The root level should never be popped */
    if ( p->lvl_idx <= 1 ) return;

    p->lvl_idx -= 1;
    free( p->levels[p->lvl_idx].domain );
}

void
syck_parser_add_level( SyckParser *p, int len, enum syck_level_status status )
{
    assert(p);
    if ( p->lvl_idx + 1 > p->lvl_capa )
    {
        p->lvl_capa += ALLOC_CT;
        S_REALLOC_N( p->levels, SyckLevel, p->lvl_capa );
    }

    // FIXME assert(len > p->levels[p->lvl_idx-1].spaces );
    p->levels[p->lvl_idx].spaces = len;
    p->levels[p->lvl_idx].ncount = 0;
    p->levels[p->lvl_idx].anctag = 0;
    p->levels[p->lvl_idx].domain = syck_strndup( p->levels[p->lvl_idx-1].domain, strlen( p->levels[p->lvl_idx-1].domain ) );
    p->levels[p->lvl_idx].status = status;
    p->lvl_idx += 1;
}

void
free_any_io( SyckParser *p )
{
    assert(p);
    switch ( p->io_type )
    {
        case syck_io_str:
            if ( p->io.str != NULL )
            {
                S_FREE( p->io.str );
                p->io.str = NULL;
            }
            break;

        case syck_io_file:
            if ( p->io.file != NULL )
            {
                S_FREE( p->io.file );
                p->io.file = NULL;
            }
            break;

        default:
            break;
    }
}

static long
syck_move_tokens( SyckParser *p )
{
    long count, skip;
    assert(p->buffer);

    if ( p->token == NULL )
        return 0;

    /* With the token at the limit nothing is kept, but the pointers
       must move to the start of the buffer */
    skip = p->limit - p->token;
    if ( skip < 0 )
        return 0;

    if ( ( count = p->token - p->buffer ) )
    {
        S_MEMMOVE( p->buffer, p->token, char, skip );
        p->token = p->buffer;
        p->marker -= count;
        p->cursor -= count;
        if (p->toktmp)
            p->toktmp -= count;
        p->limit -= count;
        p->lineptr -= count;
        p->linectptr -= count;
    }
    return skip;
}

static void
syck_check_limit( SyckParser *p, long len )
{
    if ( p->cursor == NULL )
    {
        p->cursor = p->buffer;
        p->lineptr = p->buffer;
        p->linectptr = p->buffer;
        p->marker = p->buffer;
    }
    p->limit = p->buffer + len;
}

/*
 * Reads from the IO into buf, starting at skip.
 * Returns the new length of buf.
 */
static long
syck_parser_io_read( SyckParser *p, char *buf, long max_size, long skip )
{
    if ( p->io_type == syck_io_str )
    {
        return (p->io.str->read)( buf, p->io.str, max_size, skip );
    }
    return (p->io.file->read)( buf, p->io.file, max_size, skip );
}

/*
 * Detects the encoding by one of the 5 BOM's at the start of the stream,
 * and strips it. See https://yaml.org/spec/1.2.2/#52-character-encodings
 * Returns the number of raw bytes, which are read ahead into the buffer.
 */
static long
syck_parser_read_bom( SyckParser *p )
{
    /* UTF-32LE starts with the UTF-16LE BOM */
    static const struct {
        unsigned char bom[4];
        int len;
        enum syck_parser_input input_type;
    } boms[] = {
        { { 0x00, 0x00, 0xFE, 0xFF }, 4, syck_yaml_utf32be },
        { { 0xFF, 0xFE, 0x00, 0x00 }, 4, syck_yaml_utf32 },
        { { 0xFE, 0xFF, 0x00, 0x00 }, 2, syck_yaml_utf16be },
        { { 0xFF, 0xFE, 0x00, 0x00 }, 2, syck_yaml_utf16 },
        { { 0xEF, 0xBB, 0xBF, 0x00 }, 3, syck_yaml_utf8 }
    };
    long len = 0, n;
    size_t i;

    /* a custom reader may return less */
    while ( len < 4 && ( n = syck_parser_io_read( p, p->buffer, 4, len ) ) > len )
    {
        len = n;
    }
    for ( i = 0; i < sizeof( boms ) / sizeof( boms[0] ); i++ )
    {
        if ( len >= boms[i].len && memcmp( p->buffer, boms[i].bom, boms[i].len ) == 0 )
        {
            p->input_type = boms[i].input_type;
            len -= boms[i].len;
            S_MEMMOVE( p->buffer, p->buffer + boms[i].len, char, len );
            p->buffer[len] = '\0';
            break;
        }
    }
    return len;
}

/* Invalid UTF-16 or UTF-32 is replaced by U+FFFD */
#define UTF_REPLACEMENT 0xFFFDUL
#define UTF_IS_HIGH_SURROGATE(cp) ( (cp) >= 0xD800UL && (cp) <= 0xDBFFUL )
#define UTF_IS_LOW_SURROGATE(cp)  ( (cp) >= 0xDC00UL && (cp) <= 0xDFFFUL )

static unsigned long
syck_utf_unit( const unsigned char *s, int unit, int be )
{
    if ( unit == 2 )
    {
        return be ? ( (unsigned long)s[0] << 8 | s[1] )
                  : ( (unsigned long)s[1] << 8 | s[0] );
    }
    return be ? ( (unsigned long)s[0] << 24 | (unsigned long)s[1] << 16 | (unsigned long)s[2] << 8 | s[3] )
              : ( (unsigned long)s[3] << 24 | (unsigned long)s[2] << 16 | (unsigned long)s[1] << 8 | s[0] );
}

/* Writes the codepoint as max. 4 bytes UTF-8 */
static char *
syck_utf8_encode( char *out, unsigned long cp )
{
    if ( cp < 0x80 )
    {
        *out++ = (char)cp;
    }
    else if ( cp < 0x800 )
    {
        *out++ = (char)( 0xC0 | ( cp >> 6 ) );
        *out++ = (char)( 0x80 | ( cp & 0x3F ) );
    }
    else if ( cp < 0x10000 )
    {
        *out++ = (char)( 0xE0 | ( cp >> 12 ) );
        *out++ = (char)( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
        *out++ = (char)( 0x80 | ( cp & 0x3F ) );
    }
    else
    {
        *out++ = (char)( 0xF0 | ( cp >> 18 ) );
        *out++ = (char)( 0x80 | ( ( cp >> 12 ) & 0x3F ) );
        *out++ = (char)( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
        *out++ = (char)( 0x80 | ( cp & 0x3F ) );
    }
    return out;
}

/*
 * Reads UTF-16 or UTF-32 from the IO, and converts it to UTF-8 into the
 * parser buffer, starting at skip. The lexer only sees UTF-8.
 * nraw bytes are already read ahead into the buffer.
 * Returns the new length of the buffer.
 */
static long
syck_parser_read_utf( SyckParser *p, long max_size, long skip, long nraw )
{
    unsigned char raw[SYCK_BUFFERSIZE + 4];
    const int unit = ( p->input_type == syck_yaml_utf16 || p->input_type == syck_yaml_utf16be ) ? 2 : 4;
    const int be = ( p->input_type == syck_yaml_utf16be || p->input_type == syck_yaml_utf32be );
    char *out = p->buffer + skip;
    long want, len, i;

    if ( max_size < 0 || max_size > SYCK_BUFFERSIZE - 1 )
    {
        max_size = SYCK_BUFFERSIZE - 1;
    }
    /*
     * 4 bytes of UTF-32 need max. 4 bytes of UTF-8,
     * 2 bytes of UTF-16 max. 3, plus 3 for the 2nd half of a surrogate
     * pair, which is read over the limit.
     */
    want = max_size - skip;
    want = unit == 2 ? ( want - 3 ) / 3 * 2 : want / 4 * 4;

    len = nraw;
    S_MEMCPY( raw, out, char, len );
    if ( want > len )
    {
        len = syck_parser_io_read( p, (char *)raw, want, len );
    }
    /* complete a code unit or surrogate pair, which the reader did split */
    while ( len )
    {
        long n, missing = ( unit - len % unit ) % unit;
        if ( !missing && unit == 2 && len <= want &&
             UTF_IS_HIGH_SURROGATE( syck_utf_unit( raw + len - 2, 2, be ) ) )
        {
            missing = 2;
        }
        if ( !missing )
            break;
        n = syck_parser_io_read( p, (char *)raw, len + missing, len );
        if ( n <= len ) /* EOF */
            break;
        len = n;
    }

    for ( i = 0; i + unit <= len; i += unit )
    {
        unsigned long cp = syck_utf_unit( raw + i, unit, be );
        if ( unit == 2 && UTF_IS_HIGH_SURROGATE( cp ) && i + 4 <= len )
        {
            unsigned long lo = syck_utf_unit( raw + i + 2, 2, be );
            if ( UTF_IS_LOW_SURROGATE( lo ) )
            {
                cp = 0x10000UL + ( ( cp - 0xD800UL ) << 10 ) + ( lo - 0xDC00UL );
                i += 2;
            }
        }
        if ( cp > 0x10FFFFUL || UTF_IS_HIGH_SURROGATE( cp ) || UTF_IS_LOW_SURROGATE( cp ) )
        {
            cp = UTF_REPLACEMENT;
        }
        out = syck_utf8_encode( out, cp );
    }
    if ( i < len ) /* truncated */
    {
        out = syck_utf8_encode( out, UTF_REPLACEMENT );
    }
    *out = '\0';
    return out - p->buffer;
}

long
syck_parser_read( SyckParser *p )
{
    return syck_parser_readlen( p, SYCK_BUFFERSIZE - 1 );
}

long
syck_parser_readlen( SyckParser *p, long max_size )
{
    long len, skip, nraw = 0;
    assert(p);

    skip = syck_move_tokens( p );
    /* at the start of the stream */
    if ( p->cursor == NULL && p->input_type == syck_yaml_utf8 )
    {
        nraw = syck_parser_read_bom( p );
    }
    switch ( p->input_type )
    {
        case syck_yaml_utf16:
        case syck_yaml_utf16be:
        case syck_yaml_utf32:
        case syck_yaml_utf32be:
            len = syck_parser_read_utf( p, max_size, skip, nraw );
            break;

        case syck_yaml_utf8:
        case syck_bytecode_utf8:
        default:
            len = syck_parser_io_read( p, p->buffer, max_size, skip + nraw );
            break;
    }
    syck_check_limit( p, len );
    return len;
}

SYMID
syck_parse( SyckParser *p )
{
    assert(p);
    syck_st_free( p );
    syck_parser_reset_levels( p );
    /* a %YAML directive is only valid for its document */
    p->version_major = 0;
    p->version_minor = 0;
    /* and its --- and ... markers */
    p->doctype = syck_doctype_none;
    syckparse( p );
    DPRINTF ((stderr, "DEBUG %s root=%lu\n", __FUNCTION__, p->root));
    return p->root;
}

void
syck_default_error_handler( SyckParser *p, const char *msg )
{
    printf( "Error at [Line %d, Col %ld]: %s\n",
        p->linect,
        p->cursor - p->lineptr,
        msg );
}

int syck_str_is_unquotable_integer(const char* str, long len) {
    int idx;

    if(!str) return 0; /* Don't parse null strings */
    if(len < 1) return 0; /* empty strings can't be numbers */
    if(len > 9) return 0; /* Ints larger than 9 digits (32bit) might not portable. Force a string. */

    if(str[0] == '0' && len == 1) return 1; /* 0 is unquoted. */
    if(str[0] == '-') {str++; len --;} /* supress the leading '-' sign if detected for testing purposes only. */
    if(str[0]  == '0') return 0; /* Octals need to be quoted or you lose data converting them to an integer. This also accidentally blocks -0 which probably needs to be quoted. */

    /* Look for illegal characters */
    for ( idx = 1; idx < len; idx++ ) {
        if(!isdigit(str[idx])) return 0;
    }

    return 1;
}
