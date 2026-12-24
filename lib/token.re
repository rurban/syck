/*
 * token.re
 *
 * $Author: why $
 * $Date: 2005-09-21 02:42:51 +0300 (Wed, 21 Sep 2005) $
 *
 * Copyright (C) 2003 why the lucky stiff
 */
#include "syck.h"
#include "gram.h"
#include "bytecode.h"
#include <assert.h>
#include <string.h>
#include <ctype.h>

/*
 * Allocate quoted strings in chunks
 */
#define QUOTELEN    1024

/*
 * They do my bidding...
 */
#define YYCTYPE     char
#define YYCURSOR    parser->cursor
#define YYMARKER    parser->marker
#define YYLIMIT     parser->limit
#define YYTOKEN     parser->token
#define YYTOKTMP    parser->toktmp
#define YYLINEPTR   parser->lineptr
#define YYLINECTPTR parser->linectptr
#define YYLINE      parser->linect
#define YYFILL(n)   syck_parser_read(parser)

/*
 * Repositions the cursor at `n' offset from the token start.
 * Only works in `Header' and `Document' sections.
 */
#define YYPOS(n)    YYCURSOR = YYTOKEN + n

/*
 * Track line numbers
 */
#define NEWLINE(ptr) \
        YYLINEPTR = ptr + newline_len(ptr); \
        if ( YYLINEPTR > YYLINECTPTR ) { YYLINE++; YYLINECTPTR = YYLINEPTR; }

/*
 * I like seeing the level operations as macros...
 */
#define ADD_LEVEL(len, status)  syck_parser_add_level( parser, len, status )
#define POP_LEVEL()     syck_parser_pop_level( parser )
#define CURRENT_LEVEL() syck_parser_current_level( parser )

/*
 * Force a token next time around sycklex()
 */
#define FORCE_NEXT_TOKEN(tok)    parser->force_token = tok;

/*
 * The version of a "%YAML 1.2" or old "%YAML:1.0" directive
 * is needed for the implicit types of the document.
 */
#define SET_VERSION(dir) \
        parser->version_major = (dir)[6] - '0'; \
        parser->version_minor = (dir)[8] - '0'

/*
 * No token of the grammar, to fail with a syntax error.
 */
#define YAML_INVALID    1

/*
 * The BOM U+FEFF. The reader strips it at the start of the stream,
 * and converts all encodings to UTF-8.
 */
#define IS_BOM(ptr)     ( strncmp( ptr, "\xEF\xBB\xBF", 3 ) == 0 )

/*
 * Nice little macro to ensure we're YAML_IOPENed to the current level.
 * * Only use this macro in the "Document" section *
 */
#define ENSURE_YAML_IOPEN(last_lvl, to_len, reset) \
        if ( last_lvl->spaces < to_len ) \
        { \
            if ( last_lvl->status == syck_lvl_iseq || last_lvl->status == syck_lvl_imap ) \
            { \
                goto Document; \
            } \
            else \
            { \
                ADD_LEVEL( to_len, syck_lvl_doc ); \
                if ( reset == 1 ) \
                { \
                    YYPOS(0); \
                    /* the token is read again, with the same white space before */ \
                    if ( parser->lex_flags & LEX_TAB ) parser->lex_flags |= LEX_TAB_NEXT; \
                    if ( parser->lex_flags & LEX_WS ) parser->lex_flags |= LEX_WS_NEXT; \
                } \
                return YAML_IOPEN; \
            } \
        }

/*
 * Nice little macro to ensure closure of levels.
 * * Only use this macro in the "Document" section *
 */
#define ENSURE_YAML_IEND(last_lvl, to_len) \
        if ( last_lvl->spaces > to_len ) \
        { \
            syck_parser_pop_level( parser ); \
            YYPOS(0); \
            return YAML_IEND; \
        }

/*
 * Concatenates quoted string items and manages allocation
 * to the quoted string
 */
#define QUOTECAT(s, c, i, l) \
        { \
            if ( i + 1 >= c ) \
            { \
                c += QUOTELEN; \
                S_REALLOC_N( s, char, c ); \
            } \
            s[i++] = l; \
            s[i] = '\0'; \
        }

#define QUOTECATS(s, c, i, cs, cl) \
        { \
            while ( i + cl >= c ) \
            { \
                c += QUOTELEN; \
                S_REALLOC_N( s, char, c ); \
            } \
            S_MEMCPY( s + i, cs, char, cl ); \
            i += cl; \
            s[i] = '\0'; \
        }

/*
 * Tags a plain scalar with a transfer method
 * * Use only in "Plain" section *
 */
#define RETURN_IMPLICIT() \
    { \
        SyckNode *n = syck_alloc_str(); \
        YYCURSOR = YYTOKEN; \
        n->data.str->ptr = qstr; \
        n->data.str->len = qidx; \
        n->data.str->style = scalar_plain; \
        sycklval->nodeData = n; \
        if ( parser->implicit_typing == 1 ) \
        { \
            try_tag_implicit( parser, sycklval->nodeData ); \
        } \
        return YAML_PLAIN; \
    }

/* concat the inline characters to the plain scalar */
#define PLAIN_NOT_INL() \
    if ( *(YYCURSOR - 1) == ' ' || is_newline( YYCURSOR - 1 ) ) \
    { \
        YYCURSOR--; \
    } \
    QUOTECATS(qstr, qcapa, qidx, YYTOKEN, YYCURSOR - YYTOKEN); \
    goto Plain2;

/* trim spaces off the end in case of indent */
#define PLAIN_IS_INL() \
    char *walker = qstr + qidx - 1; \
    while ( walker > qstr && ( *walker == '\n' || *walker == ' ' || *walker == '\t' ) ) \
    { \
        qidx--; \
        walker[0] = '\0'; \
        walker--; \
    }

/*
 * Handles newlines, calculates indent
 */
#define GOBBLE_UP_YAML_INDENT( ict, start ) \
    char *indent = start; \
    NEWLINE(indent); \
    while ( indent < YYCURSOR ) \
    { \
        if ( is_newline( ++indent ) ) \
        { \
            NEWLINE(indent); \
        } \
    } \
    ict = 0; \
    if ( *YYCURSOR == '\0' ) \
    { \
        ict = -1; \
        start = YYCURSOR - 1; \
    } \
    else if ( *YYLINEPTR == ' ' ) \
    { \
        ict = YYCURSOR - YYLINEPTR; \
    }

/*
 * If an indent exists at the current level, back up.
 */
#define GET_TRUE_YAML_INDENT(indt_len) \
    { \
        SyckLevel *lvl_deep = CURRENT_LEVEL(); \
        indt_len = lvl_deep->spaces; \
        if ( lvl_deep->status == syck_lvl_seq || ( indt_len == YYCURSOR - YYLINEPTR && lvl_deep->status != syck_lvl_map )  ) \
        { \
            SyckLevel *lvl_over; \
            parser->lvl_idx--; \
            lvl_over = CURRENT_LEVEL(); \
            indt_len = lvl_over->spaces; \
            parser->lvl_idx++; \
        } \
    }

/*
 * The indentation, which the next lines of a quoted scalar must exceed.
 * From its opening quote.
 */
#define GET_QUOTE_INDENT(indt_len) \
    { \
        YYCURSOR--; \
        GET_TRUE_YAML_INDENT(indt_len); \
        YYCURSOR++; \
        /* none at the top */ \
        if ( parser->lvl_idx == 2 && CURRENT_LEVEL()->status == syck_lvl_doc ) \
        { \
            indt_len = -1; \
        } \
    }

/*
 * Line folding in flow scalars: the white space around the line breaks is
 * dropped, a single break is a space, more breaks are one newline less.
 * Sets nl to the number of breaks and ind to the indentation of the last line.
 */
#define FOLD_LINES( nl, ind ) \
    { \
        char *fp; \
        char *fold_last = YYCURSOR; \
        nl = 0; \
        for ( fp = YYTOKEN; fp < YYCURSOR; fp++ ) \
        { \
            int fl = newline_len( fp ); \
            if ( fl ) \
            { \
                NEWLINE( fp ); \
                nl++; \
                fp += fl - 1; \
                fold_last = fp + 1; \
            } \
        } \
        ind = 0; \
        while ( fold_last + ind < YYCURSOR && fold_last[ind] == ' ' ) ind++; \
        if ( *YYCURSOR == '\0' ) ind = -1; \
    }

#define FOLD_CAT( nl ) \
    if ( nl <= 1 ) \
    { \
        QUOTECAT(qstr, qcapa, qidx, ' '); \
    } \
    else \
    { \
        int fi; \
        for ( fi = 0; fi < nl - 1; fi++ ) \
        { \
            QUOTECAT(qstr, qcapa, qidx, '\n'); \
        } \
    }

/*
 * What the lexer did see on the line before the token. The buffer is moved
 * with every read, so there is no looking back.
 */
#define LEX_TAB             1   /* a tab in the white space before the token */
#define LEX_WS              2   /* white space before the token */
#define LEX_TAB_NEXT        4   /* the same for the next token: the token did */
#define LEX_WS_NEXT         8   /*   include the white space after it */
#define LEX_LAST_TAB        16  /* a tab before the last token */
#define LEX_IMPLICIT_COLON  32  /* the last ':' followed a key on its line */
#define LEX_DOCSEP_LINE     64  /* the line starts with the --- marker */

/* The white space of the token from ptr on is before the next token */
#define LEX_WS_AFTER( ptr ) \
    { \
        const char *wp; \
        for ( wp = (ptr); wp < YYCURSOR; wp++ ) \
        { \
            if ( *wp == ' ' ) parser->lex_flags |= LEX_WS_NEXT; \
            if ( *wp == '\t' ) parser->lex_flags |= LEX_WS_NEXT | LEX_TAB_NEXT; \
        } \
    }

/* The block sequence entry and mapping value indicators */
#define IS_BLANK_OR_EOL( ptr ) \
    ( *(ptr) == ' ' || *(ptr) == '\t' || *(ptr) == '\0' || is_newline( ptr ) )
#define IS_SEQ_ENTRY( ptr )  ( *(ptr) == '-' && IS_BLANK_OR_EOL( (ptr) + 1 ) )
#define IS_VALUE_IND( ptr )  ( *(ptr) == ':' && IS_BLANK_OR_EOL( (ptr) + 1 ) )

/* A quoted scalar over more lines is no implicit key of a block mapping */
#define CHECK_MULTILINE_KEY() \
    if ( multiline && !in_flow && version_ge( parser, 1, 1 ) ) \
    { \
        const char *kp = YYCURSOR; \
        while ( *kp == ' ' || *kp == '\t' ) kp++; \
        if ( IS_VALUE_IND( kp ) ) \
        { \
            QUOTE_INVALID(); \
        } \
    }

/* Internal: the line did end after a possible key in a flow sequence */
#define YAML_KEYBREAK   2

/* An anchor or tag */
#define IS_PROPERTY( tok ) \
    ( (tok) == YAML_ANCHOR || (tok) == YAML_TRANSFER || (tok) == YAML_TAGURI || (tok) == YAML_ITRANSFER )

/* A document marker at the start of a line */
#define IS_DOC_MARKER( ptr ) \
    ( ( strncmp( ptr, "---", 3 ) == 0 || strncmp( ptr, "...", 3 ) == 0 ) && \
      ( (ptr)[3] == ' ' || (ptr)[3] == '\t' || (ptr)[3] == '\0' || is_newline( (ptr) + 3 ) ) )

/* A quoted scalar is a syntax error */
#define QUOTE_INVALID() \
    { \
        SyckLevel *qlvl = CURRENT_LEVEL(); \
        if ( qlvl->status == syck_lvl_str ) \
        { \
            POP_LEVEL(); \
        } \
        S_FREE( qstr ); \
        return YAML_INVALID; \
    }

/*
 * Accessory funcs later in this file.
 */
int syckwrap(void);
static void eat_comments( SyckParser *parser );

static int
newline_len( const char *ptr )
{
    if ( *ptr == '\n' )
        return 1;

    if ( *ptr == '\r' && *( ptr + 1 ) == '\n' )
        return 2;

    return 0;
}

static int
is_newline( const char *ptr )
{
    return newline_len( ptr );
}

/* The YAML version of the document: with a directive, or the default */
#define version_ge  syck_parser_version_ge

/*
 * The tag of YAML 1.1 and later as URI: "!!name" is the yaml.org type,
 * "!name" a local one, "!handle!name" is expanded by its %TAG directive, and
 * "!<uri>" is taken verbatim. NULL if it is invalid.
 */
static char *
resolve_tag( const SyckParser *parser, const char *raw, long len, int secondary )
{
    static const char yaml_prefix[] = "tag:" YAML_DOMAIN ":";
    static const char local_prefix[] = "x-private:";
    const char *prefix, *suffix = raw, *bang;
    long slen = len, plen, i, o;
    char *uri;

    if ( !secondary && len > 0 && raw[0] == '<' )
    {
        if ( len < 3 || raw[len - 1] != '>' )
        {
            return NULL;
        }
        prefix = "";
        suffix = raw + 1;
        slen = len - 2;
    }
    else if ( secondary )
    {
        prefix = syck_parser_tag_prefix( parser, "!!", 2 );
        if ( prefix == NULL ) prefix = yaml_prefix;
    }
    else if ( ( bang = memchr( raw, '!', len ) ) != NULL )
    {
        /* a named handle needs its directive */
        char *handle = S_ALLOC_N( char, ( bang - raw ) + 3 );
        handle[0] = '!';
        S_MEMCPY( handle + 1, raw, char, bang - raw + 1 );
        prefix = syck_parser_tag_prefix( parser, handle, ( bang - raw ) + 2 );
        S_FREE( handle );
        if ( prefix == NULL )
        {
            return NULL;
        }
        suffix = bang + 1;
        slen = len - ( suffix - raw );
    }
    else
    {
        prefix = syck_parser_tag_prefix( parser, "!", 1 );
        if ( prefix == NULL ) prefix = "!";
    }

    /* the flow indicators need to be escaped */
    if ( *prefix != '\0' || raw[0] != '<' )
    {
        for ( i = 0; i < slen; i++ )
        {
            if ( strchr( ",[]{}", suffix[i] ) != NULL )
            {
                return NULL;
            }
        }
    }
    plen = strlen( prefix );
    uri = S_ALLOC_N( char, plen + slen + sizeof(local_prefix) );
    o = 0;
    /* a local tag */
    if ( *prefix == '!' || ( *prefix == '\0' && slen > 0 && *suffix == '!' ) )
    {
        S_MEMCPY( uri, local_prefix, char, sizeof(local_prefix) - 1 );
        o = sizeof(local_prefix) - 1;
        if ( *prefix == '!' )
        {
            prefix++;
            plen--;
        }
        else
        {
            suffix++;
            slen--;
        }
    }
    S_MEMCPY( uri + o, prefix, char, plen );
    o += plen;
    /* with the %-escapes of the suffix */
    for ( i = 0; i < slen; i++ )
    {
        if ( suffix[i] == '%' && i + 2 < slen &&
             isxdigit( (unsigned char)suffix[i + 1] ) && isxdigit( (unsigned char)suffix[i + 2] ) )
        {
            char hex[3] = { suffix[i + 1], suffix[i + 2], '\0' };
            uri[o++] = (char)strtol( hex, NULL, 16 );
            i += 2;
        }
        else
        {
            uri[o++] = suffix[i];
        }
    }
    uri[o] = '\0';
    return uri;
}

/*
 * Does a node follow the properties on this line? Then they belong to it,
 * and not to a block collection on the next lines.
 */
static int
props_have_content( const char *p )
{
    for ( ;; )
    {
        while ( *p == ' ' || *p == '\t' ) p++;
        if ( *p == '\0' || *p == '\n' || *p == '\r' || *p == '#' )
        {
            return 0;
        }
        if ( *p != '&' && *p != '!' )
        {
            return 1;
        }
        while ( *p != ' ' && *p != '\t' && *p != '\0' && *p != '\n' && *p != '\r' ) p++;
    }
}

/* The code point as UTF-8 into buf, returns its length */
static int
utf8_encode( unsigned long cp, char *buf )
{
    if ( cp < 0x80 )
    {
        buf[0] = (char)cp;
        return 1;
    }
    if ( cp < 0x800 )
    {
        buf[0] = (char)( 0xC0 | ( cp >> 6 ) );
        buf[1] = (char)( 0x80 | ( cp & 0x3F ) );
        return 2;
    }
    if ( cp < 0x10000 )
    {
        buf[0] = (char)( 0xE0 | ( cp >> 12 ) );
        buf[1] = (char)( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
        buf[2] = (char)( 0x80 | ( cp & 0x3F ) );
        return 3;
    }
    buf[0] = (char)( 0xF0 | ( ( cp >> 18 ) & 0x07 ) );
    buf[1] = (char)( 0x80 | ( ( cp >> 12 ) & 0x3F ) );
    buf[2] = (char)( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
    buf[3] = (char)( 0x80 | ( cp & 0x3F ) );
    return 4;
}

static char
escape_seq( char ch )
{
    switch ( ch )
    {
        case '0': return '\0';
        case 'a': return 7;
        case 'b': return '\010';
        case 'e': return '\033';
        case 'f': return '\014';
        case 'n': return '\n';
        case 'r': return '\015';
        case 't': return '\t';
        case 'v': return '\013';
        default: return ch;
    }
}

/*
 * The character n after the cursor, NUL at the end. Reads more into the
 * buffer, which keeps the text from the token on.
 */
static char
block_peek( SyckParser *parser, int n )
{
    if ( YYLIMIT - YYCURSOR <= n )
    {
        syck_parser_read( parser );
    }
    return YYCURSOR + n < YYLIMIT ? YYCURSOR[n] : '\0';
}

#define BLOCK_IS_EOL( c )  ( (c) == '\n' || (c) == '\0' || ( (c) == '\r' && block_peek( parser, 1 ) == '\n' ) )

/* Over the line break at the cursor */
static void
block_skip_break( SyckParser *parser )
{
    if ( block_peek( parser, 0 ) == '\r' && block_peek( parser, 1 ) == '\n' )
    {
        YYCURSOR++;
    }
    if ( block_peek( parser, 0 ) == '\n' )
    {
        NEWLINE( YYCURSOR );
        YYCURSOR++;
    }
}

/*
 * A literal or folded block scalar, from the end of its header on.
 * The cursor is left at the line break before the next node.
 */
static int
scan_block_scalar( SyckParser *parser, YYSTYPE *sycklval, int blockType, int nlDoWhat,
                   int forceIndent, int parentIndent )
{
    int qidx = 0;
    int qcapa = 100;
    char *qstr = S_ALLOC_N( char, qcapa );
    /* the indentation of the content, once known */
    int indent = forceIndent > 0 ? ( parentIndent > 0 ? parentIndent : 0 ) + forceIndent : -1;
    /* the most spaces of the empty lines before the content */
    int max_empty = 0;
    /* the line breaks since the last line with content */
    int breaks = 0;
    int has_content = 0, prev_blank = 0;
    SyckNode *n;
    char c;

    qstr[0] = '\0';
    YYTOKEN = YYCURSOR;

    /* Only a comment may follow the header */
    while ( ( c = block_peek( parser, 0 ) ) == ' ' || c == '\t' )
    {
        YYCURSOR++;
    }
    if ( c == '#' )
    {
        while ( ( c = block_peek( parser, 0 ) ), !BLOCK_IS_EOL( c ) )
        {
            YYCURSOR++;
            YYTOKEN = YYCURSOR;
        }
    }
    else if ( !BLOCK_IS_EOL( c ) )
    {
        S_FREE( qstr );
        return YAML_INVALID;
    }
    /* at the line break of the header, or of the last line with content */
    YYTOKEN = YYCURSOR;

    while ( block_peek( parser, 0 ) != '\0' )
    {
        int ind = 0, blank;

        block_skip_break( parser );
        while ( ( indent < 0 || ind < indent ) && block_peek( parser, 0 ) == ' ' )
        {
            YYCURSOR++;
            ind++;
        }
        c = block_peek( parser, 0 );
        if ( c == '\0' )
        {
            /* the last line has spaces only, and no line break */
            if ( ind > 0 ) breaks++;
            break;
        }
        if ( BLOCK_IS_EOL( c ) )
        {
            /* an empty line */
            if ( !has_content && ind > max_empty ) max_empty = ind;
            breaks++;
            continue;
        }
        if ( indent < 0 )
        {
            /* the first line with content sets the indentation, but not with a tab */
            if ( ind <= parentIndent )
            {
                if ( c == '\t' && version_ge( parser, 1, 1 ) )
                {
                    S_FREE( qstr );
                    return YAML_INVALID;
                }
                break;
            }
            if ( max_empty > ind && version_ge( parser, 1, 1 ) )
            {
                S_FREE( qstr );
                return YAML_INVALID;
            }
            indent = ind;
        }
        else if ( ind < indent )
        {
            /* less indented, the next node */
            if ( c == '\t' && version_ge( parser, 1, 1 ) )
            {
                S_FREE( qstr );
                return YAML_INVALID;
            }
            break;
        }
        if ( ind == 0 && ( c == '-' || c == '.' ) &&
             block_peek( parser, 1 ) == c && block_peek( parser, 2 ) == c &&
             ( ( c = block_peek( parser, 3 ) ) == ' ' || c == '\t' || BLOCK_IS_EOL( c ) ) )
        {
            /* a document marker */
            break;
        }

        /* A line with content. Lines starting with white space are not folded */
        c = block_peek( parser, 0 );
        blank = ( c == ' ' || c == '\t' );
        if ( !has_content || blockType == BLOCK_LIT || prev_blank || blank )
        {
            while ( breaks-- > 0 )
            {
                QUOTECAT(qstr, qcapa, qidx, '\n');
            }
        }
        else if ( breaks == 1 )
        {
            QUOTECAT(qstr, qcapa, qidx, ' ');
        }
        else
        {
            while ( --breaks > 0 )
            {
                QUOTECAT(qstr, qcapa, qidx, '\n');
            }
        }
        while ( ( c = block_peek( parser, 0 ) ), !BLOCK_IS_EOL( c ) )
        {
            QUOTECAT(qstr, qcapa, qidx, c);
            YYCURSOR++;
            YYTOKEN = YYCURSOR;
        }
        has_content = 1;
        prev_blank = blank;
        /* the line break of this line */
        YYTOKEN = YYCURSOR;
        breaks = ( c == '\0' ) ? 0 : 1;
    }

    /* Chomping: strip all, clip to one, or keep all of the last line breaks */
    if ( nlDoWhat == NL_KEEP )
    {
        while ( breaks-- > 0 )
        {
            QUOTECAT(qstr, qcapa, qidx, '\n');
        }
    }
    else if ( nlDoWhat != NL_CHOMP && has_content && breaks > 0 )
    {
        QUOTECAT(qstr, qcapa, qidx, '\n');
    }
    /* back to the line break before the next node */
    YYCURSOR = YYTOKEN;

    n = syck_alloc_str();
    if ( parser->taguri_expansion == 1 )
    {
        n->type_id = syck_taguri( YAML_DOMAIN, "str", 3 );
    }
    else
    {
        n->type_id = syck_strndup( "str", 3 );
    }
    n->data.str->ptr = qstr;
    n->data.str->len = qidx;
    n->data.str->style = blockType == BLOCK_LIT ? scalar_literal : scalar_fold;
    sycklval->nodeData = n;
    return YAML_BLOCK;
}

/*
 * My own re-entrant sycklex() using re2c.
 * You really get used to the limited regexp.
 * It's really nice to not rely on backtracking and such.
 */
int
sycklex( YYSTYPE *sycklval, SyckParser *parser )
{
    assert(parser);
    switch ( parser->input_type )
    {
        /* the reader converts everything to UTF-8 */
        case syck_yaml_utf8:
        case syck_yaml_utf16:
        case syck_yaml_utf16be:
        case syck_yaml_utf32:
        case syck_yaml_utf32be:
        {
            const int forced = ( parser->force_token != 0 );
            int tok = sycklex_yaml_utf8( sycklval, parser );
            parser->last_token = tok;
            if ( !forced )
            {
                if ( parser->lex_flags & LEX_TAB )
                    parser->lex_flags |= LEX_LAST_TAB;
                else
                    parser->lex_flags &= ~LEX_LAST_TAB;
            }
            /* a quoted scalar is a JSON-like key in a flow collection */
            if ( tok == YAML_PLAIN &&
                 ( sycklval->nodeData->data.str->style == scalar_1quote ||
                   sycklval->nodeData->data.str->style == scalar_2quote ) )
            {
                parser->last_token = '"';
            }
            return tok;
        }

        case syck_bytecode_utf8:
            return sycklex_bytecode_utf8( sycklval, parser );

        default:
            break;
    }
    return YAML_DOCSEP;
}

/*
 * Parser for standard YAML [UTF-8]
 */
int
sycklex_yaml_utf8( YYSTYPE *sycklval, SyckParser *parser )
{
    int doc_level = 0;
    /* a line break before the token, in this call */
    int saw_newline = 0;
    if ( YYCURSOR == NULL )
    {
        syck_parser_read( parser );
    }

    if ( parser->force_token != 0 )
    {
        int t = parser->force_token;
        parser->force_token = 0;
        return t;
    }

    /* the white space, which the last token did include */
    {
        const int next = parser->lex_flags;
        parser->lex_flags &= ~( LEX_TAB | LEX_WS | LEX_TAB_NEXT | LEX_WS_NEXT );
        if ( next & LEX_TAB_NEXT ) parser->lex_flags |= LEX_TAB;
        if ( next & LEX_WS_NEXT ) parser->lex_flags |= LEX_WS;
    }

/*!re2c

YWORDC = [A-Za-z0-9_-] ;
YWORDP = [A-Za-z0-9_-\.] ;
LF = ( "\n" | "\r\n" ) ;
SPC = " " ;
TAB = "\t" ;
SPCTAB = ( SPC | TAB ) ;
ENDSPC = ( SPCTAB+ | LF ) ;
YINDENT = LF ( SPC | LF )* ;
NULL = [\000] ;
ANY = [\001-\377] ;
ISEQO = "[" ;
ISEQC = "]" ;
IMAPO = "{" ;
IMAPC = "}" ;
CDELIMS = ( ISEQC | IMAPC ) ;
ALLX = ( ":" ENDSPC ) ;
DIR = "%" YWORDP+ ":" YWORDP+ ;
YBLOCK = [>|] [-+0-9]* ENDSPC ;
HEX = [0-9A-Fa-f] ;
ESCSEQ = ["\\abefnrtv0] ;
QFOLD = SPCTAB* LF ( SPCTAB* LF )* SPCTAB* ;
ANCHORC = [^ \t\r\n\000,\[\]{}] ;
DIRLINE = "%" [A-Za-z] [^\r\n\000]* ;
VERSION_DIR = "%YAML " [0-1] "." [0-9] ENDSPC ;

*/

    if ( YYLINEPTR != YYCURSOR )
    {
        goto Document;
    }

Header:

    YYTOKEN = YYCURSOR;

/*!re2c

"---" ENDSPC        {   SyckLevel *lvl = CURRENT_LEVEL();
                        if ( lvl->status == syck_lvl_header )
                        {
                            parser->doctype |= syck_doctype_start;
                            parser->lex_flags |= LEX_DOCSEP_LINE;
                            YYPOS(3);
                            goto Directive;
                        }
                        else
                        {
                            ENSURE_YAML_IEND(lvl, -1);
                            YYPOS(0);
                            return 0;
                        }
                    }

"..." ENDSPC        {   SyckLevel *lvl = CURRENT_LEVEL();
                        /* the end of this document, not of the previous one */
                        if ( lvl->status != syck_lvl_header ||
                             ( parser->doctype & syck_doctype_start ) )
                        {
                            parser->doctype |= syck_doctype_end;
                        }
                        if ( lvl->status == syck_lvl_header )
                        {
                            /* only a comment may follow */
                            if ( !is_newline( YYCURSOR - 1 ) && *YYCURSOR != '#' &&
                                 *YYCURSOR != '\0' && !is_newline( YYCURSOR ) )
                            {
                                return YAML_INVALID;
                            }
                            goto Header;
                        }
                        else
                        {
                            ENSURE_YAML_IEND(lvl, -1);
                            YYPOS(0);
                            return 0;
                        }
                        return 0;
                    }

"#"                 {   eat_comments( parser );
                        goto Header;
                    }

NULL                {   SyckLevel *lvl = CURRENT_LEVEL();
                        ENSURE_YAML_IEND(lvl, -1);
                        YYPOS(0);
                        return 0;
                    }

DIRLINE             {   SyckLevel *lvl = CURRENT_LEVEL();
                        const long len = YYCURSOR - YYTOKEN;
                        int version = 0;
                        /* only before a document */
                        if ( lvl->status != syck_lvl_header )
                        {
                            YYPOS(0);
                            goto Document;
                        }
                        if ( len >= 9 && strncmp( YYTOKEN, "%YAML ", 6 ) == 0 &&
                             isdigit( (unsigned char)YYTOKEN[6] ) && YYTOKEN[7] == '.' &&
                             isdigit( (unsigned char)YYTOKEN[8] ) &&
                             ( len == 9 || YYTOKEN[9] == ' ' || YYTOKEN[9] == '\t' ) )
                        {
                            /* nothing but a comment may follow */
                            const char *rest = YYTOKEN + 9;
                            while ( rest < YYCURSOR && ( *rest == ' ' || *rest == '\t' ) ) rest++;
                            if ( rest < YYCURSOR && *rest != '#' )
                            {
                                return YAML_INVALID;
                            }
                            sycklval->name = syck_strndup( YYTOKEN + 6, 3 );
                            SET_VERSION( YYTOKEN );
                            version = 1;
                        }
                        else if ( len >= 5 && strncmp( YYTOKEN, "%YAML", 5 ) == 0 &&
                                  ( len == 5 || YYTOKEN[5] == ' ' || YYTOKEN[5] == '\t' ) )
                        {
                            /* no version */
                            return YAML_INVALID;
                        }
                        else if ( len > 5 && strncmp( YYTOKEN, "%TAG ", 5 ) == 0 )
                        {
                            /* %TAG !handle! prefix */
                            const char *handle = YYTOKEN + 5, *hend, *prefix, *pend;
                            while ( *handle == ' ' || *handle == '\t' ) handle++;
                            hend = handle;
                            while ( hend < YYCURSOR && *hend != ' ' && *hend != '\t' ) hend++;
                            prefix = hend;
                            while ( prefix < YYCURSOR && ( *prefix == ' ' || *prefix == '\t' ) ) prefix++;
                            pend = prefix;
                            while ( pend < YYCURSOR && *pend != ' ' && *pend != '\t' ) pend++;
                            if ( hend == handle || *handle != '!' || hend[-1] != '!' || pend == prefix ||
                                 !syck_parser_add_tag_directive( parser, handle, hend - handle,
                                                                 prefix, pend - prefix ) )
                            {
                                return YAML_INVALID;
                            }
                        }
                        /* other directives are reserved, and ignored */
                        if ( is_newline( YYCURSOR ) )
                        {
                            NEWLINE( YYCURSOR );
                            YYCURSOR = YYLINEPTR;
                        }
                        if ( version )
                        {
                            return YAML_VERSION_DIR;
                        }
                        goto Header;
                    }

VERSION_DIR         {   sycklval->name = syck_strndup( YYTOKEN + 6, YYCURSOR - YYTOKEN - 7);
                        SET_VERSION( YYTOKEN );
                        DPRINTF ((stderr, "DEBUG '%%YAML %s'\n", sycklval->name));
                        /* stay in the header, up to the --- on the next lines */
                        if ( is_newline( YYCURSOR - 1 ) )
                        {
                            NEWLINE( YYCURSOR - 1 );
                        }
                        else
                        {
                            /* the comment might refill the buffer, no look behind then */
                            if ( *YYCURSOR == '#' )
                            {
                                YYCURSOR++;
                                eat_comments( parser );
                            }
                            if ( is_newline( YYCURSOR ) )
                            {
                                NEWLINE( YYCURSOR );
                                YYCURSOR = YYLINEPTR;
                            }
                        }
                        return YAML_VERSION_DIR;
                    }

YINDENT             {   GOBBLE_UP_YAML_INDENT( doc_level, YYTOKEN );
                        saw_newline = 1;
                        parser->lex_flags = ( parser->lex_flags & ~( LEX_TAB | LEX_DOCSEP_LINE ) ) | LEX_WS;
                        goto Header;
                    }

SPCTAB+             {   doc_level = YYCURSOR - YYLINEPTR;
                        parser->lex_flags |= LEX_WS;
                        if ( memchr( YYTOKEN, '\t', YYCURSOR - YYTOKEN ) != NULL )
                        {
                            parser->lex_flags |= LEX_TAB;
                        }
                        goto Header;
                    }

ANY                 {   if ( IS_BOM( YYTOKEN ) )
                        {
                            /* A BOM may only start a document */
                            SyckLevel *lvl = CURRENT_LEVEL();
                            if ( lvl->status != syck_lvl_header &&
                                 strncmp( YYTOKEN + 3, "---", 3 ) != 0 )
                            {
                                return YAML_INVALID;
                            }
                            YYPOS(3);
                            YYLINEPTR = YYCURSOR;
                            goto Header;
                        }
                        YYPOS(0);
                        goto Document;
                    }

*/

Document:
    {
        SyckLevel *lvl = CURRENT_LEVEL();
        if ( lvl->status == syck_lvl_header )
        {
            lvl->status = syck_lvl_doc;
        }

        YYTOKEN = YYCURSOR;

/*!re2c

YINDENT             {   /* Isolate spaces */
                        int indt_len;
                        GOBBLE_UP_YAML_INDENT( indt_len, YYTOKEN );
                        lvl = CURRENT_LEVEL();
                        doc_level = 0;
                        saw_newline = 1;
                        parser->lex_flags = ( parser->lex_flags & ~( LEX_TAB | LEX_DOCSEP_LINE ) ) | LEX_WS;

                        /* XXX: Comment lookahead */
                        if ( *YYCURSOR == '#' )
                        {
                            goto Document;
                        }
                        /* A line with white space only is empty, also with tabs,
                           as is one with a comment after them */
                        if ( *YYCURSOR == '\t' )
                        {
                            char *p = YYCURSOR;
                            while ( *p == ' ' || *p == '\t' ) p++;
                            if ( is_newline( p ) || *p == '#' || *p == '\0' )
                            {
                                YYCURSOR = p;
                                goto Document;
                            }
                        }

                        /* Ignore indentation inside inlines */
                        if ( lvl->status == syck_lvl_iseq || lvl->status == syck_lvl_imap )
                        {
                            /* The implicit key of a single pair in a flow sequence
                               must be on one line. See the ":" below */
                            if ( lvl->status == syck_lvl_iseq )
                            {
                                const int t = parser->last_token;
                                parser->last_token = ( t == YAML_PLAIN || t == '"' || t == ']' ||
                                                       t == '}' || t == YAML_ALIAS ) ? YAML_KEYBREAK : 0;
                            }
                            /* no document markers in a flow collection */
                            if ( indt_len == 0 && IS_DOC_MARKER( YYCURSOR ) )
                            {
                                return YAML_INVALID;
                            }
                            /* and indented more than its block parent, but for the closing bracket */
                            if ( indt_len >= 0 && *YYCURSOR != ']' && *YYCURSOR != '}' &&
                                 version_ge( parser, 1, 1 ) )
                            {
                                SyckLevel *blk = lvl;
                                int parentIndent;
                                while ( blk > parser->levels &&
                                        ( blk->status == syck_lvl_iseq || blk->status == syck_lvl_imap ) ) blk--;
                                parentIndent = blk->spaces;
                                if ( blk > parser->levels && ( blk->status == syck_lvl_seq ||
                                     ( blk->status == syck_lvl_doc && blk - parser->levels > 1 ) ) )
                                {
                                    parentIndent = ( blk - 1 )->spaces;
                                }
                                if ( blk->status == syck_lvl_doc && blk - parser->levels <= 1 )
                                {
                                    parentIndent = -1;
                                }
                                if ( indt_len <= parentIndent )
                                {
                                    return YAML_INVALID;
                                }
                            }
                            goto Document;
                        }

                        /*
                         * Only anchors and tags followed the `- ' or `? ' indicator.
                         * Then the node on the next line may be indented at any column
                         * deeper than its parent, not just at the column of the
                         * properties. E.g. "- !!seq\n - nested". GH #11
                         */
                        if ( lvl->anctag )
                        {
                            lvl->anctag = 0;
                            if ( indt_len < lvl->spaces && indt_len > ( lvl - 1 )->spaces )
                            {
                                lvl->spaces = indt_len;
                            }
                        }

                        /*
                         * The properties of the root node on their own line: the
                         * node follows on the next lines, at their indentation.
                         */
                        if ( parser->lvl_idx == 1 && indt_len >= 0 &&
                             ( IS_PROPERTY( parser->last_token ) || parser->last_token == YAML_DOCSEP ) )
                        {
                            doc_level = indt_len;
                            goto Document;
                        }

                        /* Also a block scalar after its properties on a line of their own */
                        if ( parser->lvl_idx > 1 && IS_PROPERTY( parser->last_token ) &&
                             ( *YYCURSOR == '|' || *YYCURSOR == '>' ) &&
                             indt_len <= lvl->spaces && indt_len > ( lvl - 1 )->spaces )
                        {
                            lvl->spaces = indt_len;
                            goto Document;
                        }

                        /*
                         * A block sequence as mapping value may be indented as its key:
                         * "key:\n- a\n- b". It gets a level of its own, at the same
                         * indentation, until a line which is not an entry.
                         */
                        if ( indt_len >= 0 && lvl->status == syck_lvl_seqx && indt_len == lvl->spaces )
                        {
                            if ( !IS_SEQ_ENTRY( YYCURSOR ) )
                            {
                                POP_LEVEL();
                                YYPOS(0);
                                return YAML_IEND;
                            }
                        }
                        else if ( indt_len >= 0 && IS_SEQ_ENTRY( YYCURSOR ) )
                        {
                            /* also as explicit key: "?\n- a\n:\n- b" */
                            if ( lvl->status == syck_lvl_seq && parser->lvl_idx > 1 &&
                                 parser->last_token == YAML_IOPEN && ( lvl - 1 )->ncount == 1 &&
                                 indt_len == ( lvl - 1 )->spaces )
                            {
                                lvl->spaces = indt_len;
                                lvl->status = syck_lvl_seqx;
                                goto Document;
                            }
                            if ( lvl->status == syck_lvl_map && indt_len == lvl->spaces &&
                                 ( parser->last_token == ':' || IS_PROPERTY( parser->last_token ) ) )
                            {
                                ADD_LEVEL( indt_len, syck_lvl_seqx );
                                return YAML_IOPEN;
                            }
                            /* its properties were on a line of their own: "key:\n  &a\n- a" */
                            if ( lvl->status == syck_lvl_doc && parser->lvl_idx > 2 &&
                                 IS_PROPERTY( parser->last_token ) && lvl->spaces > indt_len &&
                                 ( lvl - 1 )->status == syck_lvl_map && ( lvl - 1 )->spaces == indt_len )
                            {
                                lvl->spaces = indt_len;
                                lvl->status = syck_lvl_seqx;
                                return YAML_INDENT;
                            }
                        }

                        /* Check for open indent */
                        ENSURE_YAML_IEND(lvl, indt_len);
                        /*
                         * The value of an explicit key on the next line: "? key\n: value".
                         * No separator of the pairs then.
                         */
                        if ( indt_len >= 0 && lvl->ncount == 1 && indt_len == lvl->spaces &&
                             IS_VALUE_IND( YYCURSOR ) )
                        {
                            goto Document;
                        }
                        ENSURE_YAML_IOPEN(lvl, indt_len, 0);
                        if ( indt_len == -1 )
                        {
                            return 0;
                        }
                        return YAML_INDENT;
                    }

ISEQO               {   ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl = CURRENT_LEVEL();
                        lvl->anctag = 0;
                        ADD_LEVEL(lvl->spaces + 1, syck_lvl_iseq);
                        /* the line it starts on */
                        CURRENT_LEVEL()->ncount = YYLINE;
                        return YYTOKEN[0];
                    }

IMAPO               {   ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl = CURRENT_LEVEL();
                        lvl->anctag = 0;
                        ADD_LEVEL(lvl->spaces + 1, syck_lvl_imap);
                        CURRENT_LEVEL()->ncount = YYLINE;
                        return YYTOKEN[0];
                    }

CDELIMS             {   const int lines = ( lvl->status == syck_lvl_iseq || lvl->status == syck_lvl_imap )
                            && lvl->ncount != (int)YYLINE;
                        POP_LEVEL();
                        /* a comment needs a space before */
                        if ( *YYCURSOR == '#' )
                        {
                            return YAML_INVALID;
                        }
                        /* an implicit key of a block mapping must be on one line */
                        lvl = CURRENT_LEVEL();
                        if ( lines && lvl->status != syck_lvl_iseq && lvl->status != syck_lvl_imap )
                        {
                            const char *p = YYCURSOR;
                            while ( *p == ' ' || *p == '\t' ) p++;
                            if ( IS_VALUE_IND( p ) )
                            {
                                return YAML_INVALID;
                            }
                        }
                        return YYTOKEN[0];
                    }

","                 {   /* no space needed in a flow collection */
                        if ( lvl->status == syck_lvl_iseq || lvl->status == syck_lvl_imap )
                        {
                            return YYTOKEN[0];
                        }
                        ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        goto Plain;
                    }

":"                 {   /*
                         * JSON-like: no space needed for the value of a quoted scalar
                         * or flow collection as key in a flow collection.
                         */
                        if ( ( lvl->status == syck_lvl_iseq || lvl->status == syck_lvl_imap ) &&
                             ( parser->last_token == '"' || parser->last_token == ']' ||
                               parser->last_token == '}' ) )
                        {
                            return YYTOKEN[0];
                        }
                        /* nor before the next entry: "{key:, a: b}" */
                        if ( ( lvl->status == syck_lvl_iseq || lvl->status == syck_lvl_imap ) &&
                             ( *YYCURSOR == ',' || *YYCURSOR == ']' || *YYCURSOR == '}' ) )
                        {
                            return YYTOKEN[0];
                        }
                        /* the indicator at the end of the stream */
                        if ( *YYCURSOR == '\0' )
                        {
                            goto ValueIndicator;
                        }
                        ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        goto Plain;
                    }

[:,] ENDSPC         {
ValueIndicator:
                        parser->lex_flags &= ~LEX_IMPLICIT_COLON;
                        if ( *YYTOKEN == ':' && lvl->status != syck_lvl_imap && lvl->status != syck_lvl_iseq )
                        {
                            /* A block mapping does not start on the line of the --- */
                            if ( lvl->status != syck_lvl_map && version_ge( parser, 1, 2 ) &&
                                 ( parser->lex_flags & LEX_DOCSEP_LINE ) )
                            {
                                return YAML_INVALID;
                            }
                            /* The indentation of a key counts, so no tab before it */
                            if ( version_ge( parser, 1, 1 ) && lvl->ncount != 1 && !saw_newline &&
                                 ( parser->lex_flags & LEX_LAST_TAB ) &&
                                 ( parser->last_token == YAML_PLAIN || parser->last_token == '"' ||
                                   parser->last_token == YAML_ALIAS ) )
                            {
                                return YAML_INVALID;
                            }
                            /* a value without a key starts the mapping */
                            ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                            lvl->status = syck_lvl_map;
                            /*
                             * The value of the explicit key is a node of its own,
                             * indented as the entry of a sequence: ": key: value"
                             */
                            if ( lvl->ncount != 1 )
                            {
                                parser->lex_flags |= LEX_IMPLICIT_COLON;
                            }
                            else
                            {
                                lvl->ncount = 0;
                                lvl->anctag = 0;
                                LEX_WS_AFTER( YYTOKEN + 1 );
                                FORCE_NEXT_TOKEN(YAML_IOPEN);
                                if ( *YYCURSOR == '#' || is_newline( YYCURSOR ) || is_newline( YYCURSOR - 1 ) )
                                {
                                    YYCURSOR--;
                                    ADD_LEVEL((YYTOKEN + 1) - YYLINEPTR, syck_lvl_seq);
                                }
                                else
                                {
                                    ADD_LEVEL(YYCURSOR - YYLINEPTR, syck_lvl_seq);
                                    CURRENT_LEVEL()->anctag = 1;
                                }
                                return ':';
                            }
                        }
                        /* the key of a single pair in a flow sequence is on one line */
                        if ( *YYTOKEN == ':' && lvl->status == syck_lvl_iseq &&
                             parser->last_token == YAML_KEYBREAK && version_ge( parser, 1, 1 ) )
                        {
                            return YAML_INVALID;
                        }
                        lvl->anctag = 0;
                        YYPOS(1);
                        return YYTOKEN[0];
                    }

[-?] ENDSPC         {   /* an explicit key in a flow collection, but no block sequence */
BlockIndicator:
                        if ( lvl->status == syck_lvl_iseq || lvl->status == syck_lvl_imap )
                        {
                            if ( *YYTOKEN == '?' )
                            {
                                YYPOS(1);
                                return '?';
                            }
                            if ( version_ge( parser, 1, 1 ) )
                            {
                                return YAML_INVALID;
                            }
                        }
                        /* Its indentation counts, so no tab before it */
                        if ( version_ge( parser, 1, 1 ) && ( parser->lex_flags & LEX_TAB ) )
                        {
                            return YAML_INVALID;
                        }
                        /* A block sequence does not start after a key or a property
                           on the same line */
                        if ( *YYTOKEN == '-' && version_ge( parser, 1, 1 ) && !saw_newline &&
                             ( ( parser->last_token == ':' && ( parser->lex_flags & LEX_IMPLICIT_COLON ) ) ||
                               IS_PROPERTY( parser->last_token ) ) )
                        {
                            return YAML_INVALID;
                        }
                        ENSURE_YAML_IOPEN(lvl, YYTOKEN - YYLINEPTR, 1);
                        lvl->anctag = 0;
                        LEX_WS_AFTER( YYTOKEN + 1 );
                        /* an explicit key, its value might follow on the next lines */
                        if ( *YYTOKEN == '?' )
                        {
                            lvl->ncount = 1;
                        }
                        FORCE_NEXT_TOKEN(YAML_IOPEN);
                        if ( *YYCURSOR == '#' || is_newline( YYCURSOR ) || is_newline( YYCURSOR - 1 ) )
                        {
                            YYCURSOR--;
                            ADD_LEVEL((YYTOKEN + 1) - YYLINEPTR, syck_lvl_seq);
                        }
                        else /* spaces followed by content uses the space as indentation */
                        {
                            ADD_LEVEL(YYCURSOR - YYLINEPTR, syck_lvl_seq);
                            /* no content yet, see YINDENT */
                            CURRENT_LEVEL()->anctag = 1;
                        }
                        return YYTOKEN[0];
                    }

"&" ANCHORC+        {   /* Before YAML 1.2 only words */
                        if ( version_ge( parser, 1, 2 ) )
                        {
                            /* with a node on this line it is not the anchor of a
                               block collection */
                            if ( props_have_content( YYCURSOR ) )
                            {
                                ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                            }
                        }
                        else
                        {
                            char *w = YYTOKEN + 1;
                            while ( w < YYCURSOR && ( isalnum( (unsigned char)*w ) || *w == '_' || *w == '-' ) ) w++;
                            if ( w == YYTOKEN + 1 )
                            {
                                YYCURSOR = YYTOKEN + 1;
                                ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                                lvl->anctag = 0;
                                goto Plain;
                            }
                            YYCURSOR = w;
                        }
                        sycklval->name = syck_strndup( YYTOKEN + 1, YYCURSOR - YYTOKEN - 1 );
                        DPRINTF ((stderr, "DEBUG Anchor '%s' %p\n", sycklval->name, sycklval->name));

                        /*
                         * Remove previous anchors of the same name.  Since the parser will likely
                         * construct deeper nodes first, we want those nodes to be placed in the
                         * queue for matching at a higher level of indentation.
                         */
                        syck_hdlr_remove_anchor(parser, sycklval->name);
                        return YAML_ANCHOR;
                    }

"*" ANCHORC+        {   ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        if ( !version_ge( parser, 1, 2 ) )
                        {
                            char *w = YYTOKEN + 1;
                            while ( w < YYCURSOR && ( isalnum( (unsigned char)*w ) || *w == '_' || *w == '-' ) ) w++;
                            if ( w == YYTOKEN + 1 )
                            {
                                YYCURSOR = YYTOKEN + 1;
                                goto Plain;
                            }
                            YYCURSOR = w;
                        }
                        sycklval->name = syck_strndup( YYTOKEN + 1, YYCURSOR - YYTOKEN - 1 );
                        DPRINTF ((stderr, "DEBUG Alias '%s'\n", sycklval->name));
                        return YAML_ALIAS;
                    }

"!!"                {   /* With YAML 1.0 "!!" is the private type, later the
                           yaml.org type. Keep the 2nd "!" in the name then. */
                        const int major = parser->version_major || parser->version_minor
                            ? parser->version_major : parser->default_major;
                        const int minor = parser->version_major || parser->version_minor
                            ? parser->version_minor : parser->default_minor;
                        if ( major == 1 && minor == 0 )
                            YYCURSOR--;
                        else if ( version_ge( parser, 1, 2 ) && props_have_content( YYTOKEN ) )
                        {
                            ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        }
                        goto TransferMethod;
                    }
"!"                 {   if ( version_ge( parser, 1, 2 ) && props_have_content( YYTOKEN ) )
                        {
                            ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        }
                        goto TransferMethod;
                    }

"'"                 {   ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        goto SingleQuote; }

"\""                {   ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        goto DoubleQuote; }

YBLOCK              {   ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        if ( is_newline( YYCURSOR - 1 ) )
                        {
                            YYCURSOR--;
                        }
                        goto ScalarBlock;
                    }

"#"                 {   /* a comment needs white space before */
                        if ( !( parser->lex_flags & LEX_WS ) && YYTOKEN != YYLINEPTR &&
                             version_ge( parser, 1, 1 ) )
                        {
                            return YAML_INVALID;
                        }
                        eat_comments( parser );
                        goto Document;
                    }

[>|] [-+0-9]* "#"   {   /* also after a block scalar header */
                        if ( version_ge( parser, 1, 1 ) )
                        {
                            return YAML_INVALID;
                        }
                        YYPOS(1);
                        ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        goto Plain;
                    }

SPCTAB+             {   parser->lex_flags |= LEX_WS;
                        if ( memchr( YYTOKEN, '\t', YYCURSOR - YYTOKEN ) != NULL )
                        {
                            parser->lex_flags |= LEX_TAB;
                        }
                        goto Document;
                    }

NULL                {   ENSURE_YAML_IEND(lvl, -1);
                        YYPOS(0);
                        return 0;
                    }

ANY                 {   if ( IS_BOM( YYTOKEN ) )
                        {
                            /* not inside a document */
                            return YAML_INVALID;
                        }
                        /* a block indicator at the end of the stream */
                        if ( ( *YYTOKEN == '-' || *YYTOKEN == '?' ) && *YYCURSOR == '\0' )
                        {
                            goto BlockIndicator;
                        }
                        /* a single dash is no plain scalar in a flow collection */
                        if ( *YYTOKEN == '-' && ( *YYCURSOR == ',' || *YYCURSOR == ']' || *YYCURSOR == '}' ) &&
                             ( lvl->status == syck_lvl_iseq || lvl->status == syck_lvl_imap ) &&
                             version_ge( parser, 1, 1 ) )
                        {
                            return YAML_INVALID;
                        }
                        ENSURE_YAML_IOPEN(lvl, doc_level, 1);
                        lvl->anctag = 0;
                        goto Plain;
                    }

*/
    }

Directive:
    {
        YYTOKTMP = YYCURSOR;

/*!re2c

DIR                 {   if ( strncmp( YYTOKTMP, "%YAML:", 6 ) == 0 && YYCURSOR - YYTOKTMP == 9 &&
                             isdigit( (unsigned char)YYTOKTMP[6] ) && YYTOKTMP[7] == '.' &&
                             isdigit( (unsigned char)YYTOKTMP[8] ) )
                        {
                            SET_VERSION( YYTOKTMP );
                        }
                        goto Directive;
                    }

SPCTAB+             {   /* before the token after the --- */
                        LEX_WS_AFTER( YYTOKTMP );
                        goto Directive;
                    }

VERSION_DIR         {   SET_VERSION( YYTOKTMP );
                        goto Directive;
                    }

ANY                 {   YYCURSOR = YYTOKTMP;
                        return YAML_DOCSEP;
                    }
*/

    }

Plain:
    {
        int qidx = 0;
        int qcapa = 100;
        char *qstr = S_ALLOC_N( char, qcapa );
        int nl_count = 0;
        SyckLevel *plvl;
        int parentIndent;

        /* an empty scalar is terminated too */
        qstr[0] = '\0';
        YYCURSOR = YYTOKEN;
        plvl = CURRENT_LEVEL();
        GET_TRUE_YAML_INDENT(parentIndent);

Plain2:
        YYTOKEN = YYCURSOR;

Plain3:

/*!re2c

QFOLD               {   int indt_len;
                        const int in_flow = ( plvl->status == syck_lvl_iseq ||
                                              plvl->status == syck_lvl_imap );
                        FOLD_LINES( nl_count, indt_len );

                        /* less indented, but not in a flow collection */
                        if ( ( !in_flow || indt_len < 0 ) && indt_len <= parentIndent )
                        {
                            nl_count = 0;
                            RETURN_IMPLICIT();
                        }
                        /* a document marker ends it */
                        if ( indt_len == 0 && IS_DOC_MARKER( YYCURSOR ) )
                        {
                            nl_count = 0;
                            RETURN_IMPLICIT();
                        }
                        /* a comment ends it too */
                        if ( *YYCURSOR == '#' )
                        {
                            nl_count = 0;
                            RETURN_IMPLICIT();
                        }
                        FOLD_CAT( nl_count );
                        goto Plain2;
                    }

ALLX                {
                        /*
                         * A multiline plain scalar cannot be used as an implicit mapping key.
                         * Example: yaml-test-suite/2CMS
                         */
                        if ( nl_count && plvl->status != syck_lvl_iseq && plvl->status != syck_lvl_imap )
                        {
                            S_FREE( qstr );
                            syckerror( parser, "syntax error" );
                            return 0;
                        }
                        /* nor as the key of a single pair in a flow sequence, but an explicit one */
                        if ( nl_count && plvl->status == syck_lvl_iseq && parser->last_token != '?' &&
                             version_ge( parser, 1, 1 ) )
                        {
                            S_FREE( qstr );
                            return YAML_INVALID;
                        }
                        /* the value indicator on the next line: drop the folded break */
                        if ( plvl->status == syck_lvl_iseq || plvl->status == syck_lvl_imap )
                        {
                            PLAIN_IS_INL();
                        }
                        RETURN_IMPLICIT();
                    }

":" [,\]}]          {   /* the value is omitted in a flow collection */
                        if ( plvl->status == syck_lvl_iseq || plvl->status == syck_lvl_imap )
                        {
                            RETURN_IMPLICIT();
                        }
                        YYCURSOR--;
                        QUOTECATS(qstr, qcapa, qidx, YYTOKEN, YYCURSOR - YYTOKEN);
                        goto Plain2;
                    }

"," ENDSPC?         {   if ( plvl->status != syck_lvl_iseq && plvl->status != syck_lvl_imap )
                        {
                            PLAIN_NOT_INL();
                        }
                        else
                        {
                            PLAIN_IS_INL();
                        }
                        RETURN_IMPLICIT();
                    }

IMAPC               {   if ( plvl->status != syck_lvl_imap )
                        {
                            PLAIN_NOT_INL();
                        }
                        else
                        {
                            PLAIN_IS_INL();
                        }
                        RETURN_IMPLICIT();
                    }

ISEQC               {   if ( plvl->status != syck_lvl_iseq )
                        {
                            PLAIN_NOT_INL();
                        }
                        else
                        {
                            PLAIN_IS_INL();
                        }
                        RETURN_IMPLICIT();
                    }

SPCTAB "#"          {   eat_comments( parser );
                        RETURN_IMPLICIT();
                    }

NULL                {   RETURN_IMPLICIT(); }

SPCTAB              {   if ( qidx == 0 )
                        {
                            goto Plain2;
                        }
                        else
                        {
                            goto Plain3;
                        }
                    }

ANY                 {   QUOTECATS(qstr, qcapa, qidx, YYTOKEN, YYCURSOR - YYTOKEN);
                        goto Plain2;
                    }

*/
    }

SingleQuote:
    {
        int qidx = 0;
        int qcapa = 100;
        char *qstr = S_ALLOC_N( char, qcapa );
        int parentIndent;
        int multiline = 0;
        const int in_flow = ( CURRENT_LEVEL()->status == syck_lvl_iseq ||
                              CURRENT_LEVEL()->status == syck_lvl_imap );

        GET_QUOTE_INDENT(parentIndent);
        qstr[0] = '\0';
SingleQuote2:
        YYTOKEN = YYCURSOR;

/*!re2c

QFOLD               {   int indt_len;
                        int nl_count = 0;
                        SyckLevel *lvl;
                        FOLD_LINES( nl_count, indt_len );
                        lvl = CURRENT_LEVEL();

                        /* no document markers, and indented as its parent */
                        if ( ( indt_len == 0 && IS_DOC_MARKER( YYCURSOR ) ) ||
                             ( !in_flow && indt_len >= 0 && indt_len <= parentIndent &&
                               version_ge( parser, 1, 1 ) ) )
                        {
                            QUOTE_INVALID();
                        }
                        if ( lvl->status != syck_lvl_str )
                        {
                            ADD_LEVEL( indt_len, syck_lvl_str );
                        }
                        FOLD_CAT( nl_count );
                        multiline = 1;
                        goto SingleQuote2;
                    }

"''"                {   QUOTECAT(qstr, qcapa, qidx, '\'');
                        goto SingleQuote2;
                    }

NULL                {   /* not closed */
                        YYCURSOR--;
                        QUOTE_INVALID();
                    }

"'"                 {   SyckLevel *lvl;
                        SyckNode *n;
                        CHECK_MULTILINE_KEY();
                        n = syck_alloc_str();
                        lvl = CURRENT_LEVEL();

                        if ( lvl->status == syck_lvl_str )
                        {
                            POP_LEVEL();
                        }
                        if ( ((SyckParser *)parser)->taguri_expansion == 1 )
                        {
                            n->type_id = syck_taguri( YAML_DOMAIN, "str", 3 );
                        }
                        else
                        {
                            n->type_id = syck_strndup( "str", 3 );
                        }
                        n->data.str->ptr = qstr;
                        n->data.str->len = qidx;
                        n->data.str->style = scalar_1quote;
                        sycklval->nodeData = n;
                        return YAML_PLAIN;
                    }

ANY                 {   QUOTECAT(qstr, qcapa, qidx, *(YYCURSOR - 1));
                        goto SingleQuote2;
                    }

*/

    }


DoubleQuote:
    {
        int keep_nl = 1;
        int qidx = 0;
        int qcapa = 100;
        char *qstr = S_ALLOC_N( char, qcapa );
        int parentIndent;
        int multiline = 0;
        const int in_flow = ( CURRENT_LEVEL()->status == syck_lvl_iseq ||
                              CURRENT_LEVEL()->status == syck_lvl_imap );

        GET_QUOTE_INDENT(parentIndent);
        qstr[0] = '\0';
DoubleQuote2:
        YYTOKEN = YYCURSOR;


/*!re2c

QFOLD               {   int indt_len;
                        int nl_count = 0;
                        SyckLevel *lvl;
                        FOLD_LINES( nl_count, indt_len );
                        lvl = CURRENT_LEVEL();

                        /* no document markers, and indented as its parent */
                        if ( ( indt_len == 0 && IS_DOC_MARKER( YYCURSOR ) ) ||
                             ( !in_flow && indt_len >= 0 && indt_len <= parentIndent &&
                               version_ge( parser, 1, 1 ) ) )
                        {
                            QUOTE_INVALID();
                        }
                        if ( lvl->status != syck_lvl_str )
                        {
                            ADD_LEVEL( indt_len, syck_lvl_str );
                        }
                        if ( keep_nl == 1 )
                        {
                            FOLD_CAT( nl_count );
                        }
                        keep_nl = 1;
                        multiline = 1;
                        goto DoubleQuote2;
                    }

"\\" ESCSEQ         {   char ch = *( YYCURSOR - 1 );
                        QUOTECAT(qstr, qcapa, qidx, escape_seq( ch ));
                        goto DoubleQuote2;
                    }

"\\" [/ \t]         {   /* YAML 1.0 kept the backslash of unknown escapes */
                        if ( !version_ge( parser, 1, 1 ) )
                        {
                            QUOTECAT(qstr, qcapa, qidx, '\\');
                        }
                        QUOTECAT(qstr, qcapa, qidx, *( YYCURSOR - 1 ));
                        goto DoubleQuote2;
                    }

"\\" [N_LP]         {   char buf[4];
                        const char ch = *( YYCURSOR - 1 );
                        const int len = utf8_encode( ch == 'N' ? 0x85 : ch == '_' ? 0xA0 :
                                                     ch == 'L' ? 0x2028 : 0x2029, buf );
                        if ( !version_ge( parser, 1, 1 ) )
                        {
                            QUOTECAT(qstr, qcapa, qidx, '\\');
                            QUOTECAT(qstr, qcapa, qidx, ch);
                            goto DoubleQuote2;
                        }
                        QUOTECATS(qstr, qcapa, qidx, buf, len);
                        goto DoubleQuote2;
                    }

"\\u" HEX{4}        {   char buf[4];
                        char hex[5] = { YYTOKEN[2], YYTOKEN[3], YYTOKEN[4], YYTOKEN[5], '\0' };
                        const int len = utf8_encode( strtoul( hex, NULL, 16 ), buf );
                        if ( !version_ge( parser, 1, 1 ) )
                        {
                            QUOTECATS(qstr, qcapa, qidx, YYTOKEN, YYCURSOR - YYTOKEN);
                            goto DoubleQuote2;
                        }
                        QUOTECATS(qstr, qcapa, qidx, buf, len);
                        goto DoubleQuote2;
                    }

"\\U" HEX{8}        {   char buf[4];
                        char hex[9];
                        int len;
                        if ( !version_ge( parser, 1, 1 ) )
                        {
                            QUOTECATS(qstr, qcapa, qidx, YYTOKEN, YYCURSOR - YYTOKEN);
                            goto DoubleQuote2;
                        }
                        S_MEMCPY( hex, YYTOKEN + 2, char, 8 );
                        hex[8] = '\0';
                        len = utf8_encode( strtoul( hex, NULL, 16 ) & 0x1FFFFF, buf );
                        QUOTECATS(qstr, qcapa, qidx, buf, len);
                        goto DoubleQuote2;
                    }

"\\x" HEX HEX       {   long ch;
                        char *chr_text = syck_strndup( YYTOKEN, 4 );
                        chr_text[0] = '0';
                        ch = strtol( chr_text, NULL, 16 );
                        free( chr_text );
                        QUOTECAT(qstr, qcapa, qidx, ch);
                        goto DoubleQuote2;
                    }

"\\" SPC* LF        {   /* the escaped line break is dropped */
                        char *nl = YYTOKEN + 1;
                        while ( *nl == ' ' ) nl++;
                        if ( nl > YYTOKEN + 1 && version_ge( parser, 1, 1 ) )
                        {
                            /* an escaped space */
                            QUOTECAT(qstr, qcapa, qidx, ' ');
                            YYCURSOR = YYTOKEN + 2;
                            goto DoubleQuote2;
                        }
                        keep_nl = 0;
                        YYCURSOR = nl;
                        goto DoubleQuote2;
                    }

"\\" ANY            {   /* no such escape */
                        if ( version_ge( parser, 1, 1 ) )
                        {
                            QUOTE_INVALID();
                        }
                        QUOTECAT(qstr, qcapa, qidx, '\\');
                        YYCURSOR--;
                        goto DoubleQuote2;
                    }

NULL                {   /* not closed */
                        YYCURSOR--;
                        QUOTE_INVALID();
                    }

"\""                {   SyckLevel *lvl;
                        SyckNode *n;
                        CHECK_MULTILINE_KEY();
                        n = syck_alloc_str();
                        lvl = CURRENT_LEVEL();

                        if ( lvl->status == syck_lvl_str )
                        {
                            POP_LEVEL();
                        }
                        if ( ((SyckParser *)parser)->taguri_expansion == 1 )
                        {
                            n->type_id = syck_taguri( YAML_DOMAIN, "str", 3 );
                        }
                        else
                        {
                            n->type_id = syck_strndup( "str", 3 );
                        }
                        n->data.str->ptr = qstr;
                        n->data.str->len = qidx;
                        n->data.str->style = scalar_2quote;
                        sycklval->nodeData = n;
                        return YAML_PLAIN;
                    }

ANY                 {   QUOTECAT(qstr, qcapa, qidx, *(YYCURSOR - 1));
                        goto DoubleQuote2;
                    }

*/
    }

TransferMethod:
    {
        int qidx = 0;
        int qcapa = 100;
        char *qstr = S_ALLOC_N( char, qcapa );
        /* The tags of YAML 1.1 and later, as URI */
        const int tm_uri = ( version_ge( parser, 1, 1 ) && parser->taguri_expansion == 1 );
        const int tm_secondary = ( version_ge( parser, 1, 1 ) && YYTOKEN[1] == '!' );
        const int tm_flow = ( CURRENT_LEVEL()->status == syck_lvl_iseq ||
                              CURRENT_LEVEL()->status == syck_lvl_imap );

        qstr[0] = '\0';
TransferMethod2:
        YYTOKTMP = YYCURSOR;

/*!re2c
( ENDSPC | NULL )   {   SyckLevel *lvl;
TransferEnd:
                        YYCURSOR = YYTOKTMP;
                        /* also a "!!" without a name */
                        if ( YYCURSOR == YYTOKEN + 1 || qidx == 0 )
                        {
                            free( qstr );
                            /* no name, but freed by the grammar */
                            sycklval->name = NULL;
                            return YAML_ITRANSFER;
                        }
                        if ( tm_uri )
                        {
                            sycklval->name = resolve_tag( parser, qstr, qidx, tm_secondary );
                            free( qstr );
                            if ( sycklval->name == NULL )
                            {
                                return YAML_INVALID;
                            }
                            DPRINTF ((stderr, "DEBUG Tag '%s'\n", sycklval->name));
                            return YAML_TAGURI;
                        }

                        lvl = CURRENT_LEVEL();

                        /*
                         * URL Prefixing
                         */
                        if ( *qstr == '^' )
                        {
                            sycklval->name = S_ALLOC_N( char, qidx + strlen( lvl->domain ) );
                            sycklval->name[0] = '\0';
                            strcat( sycklval->name, lvl->domain );
                            strncat( sycklval->name, qstr + 1, qidx - 1 );
                            free( qstr );
                        }
                        else
                        {
                            char *carat = qstr;
                            char *qend = qstr + qidx;
                            while ( (++carat) < qend )
                            {
                                if ( *carat == '^' )
                                    break;
                            }

                            if ( carat < qend )
                            {
                                free( lvl->domain );
                                lvl->domain = syck_strndup( qstr, carat - qstr );
                                sycklval->name = S_ALLOC_N( char, ( qend - carat ) + strlen( lvl->domain ) );
                                sycklval->name[0] = '\0';
                                strcat( sycklval->name, lvl->domain );
                                strncat( sycklval->name, carat + 1, ( qend - carat ) - 1 );
                                free( qstr );
                            }
                            else
                            {
                                sycklval->name = qstr;
                            }
                        }

                        DPRINTF ((stderr, "DEBUG Transfer name '%s'\n", sycklval->name));
                        return YAML_TRANSFER;
                    }

[,\[\]{}]           {   /* the tag ends in a flow collection, but not a verbatim one */
                        if ( tm_uri && tm_flow && !( qidx > 0 && qstr[0] == '<' && !tm_secondary ) )
                        {
                            goto TransferEnd;
                        }
                        QUOTECAT(qstr, qcapa, qidx, *(YYCURSOR - 1));
                        goto TransferMethod2;
                    }

/*
 * URL Escapes
 */
"\\" ESCSEQ          {  char ch = *( YYCURSOR - 1 );
                        QUOTECAT(qstr, qcapa, qidx, escape_seq( ch ));
                        goto TransferMethod2;
                    }

"\\x" HEX HEX       {   long ch;
                        char *chr_text = syck_strndup( YYTOKTMP, 4 );
                        chr_text[0] = '0';
                        ch = strtol( chr_text, NULL, 16 );
                        free( chr_text );
                        QUOTECAT(qstr, qcapa, qidx, ch);
                        goto TransferMethod2;
                    }

ANY                 {   QUOTECAT(qstr, qcapa, qidx, *(YYCURSOR - 1));
                        goto TransferMethod2;
                    }
*/
    }

ScalarBlock:
    {
        int blockType = 0;
        int nlDoWhat = 0;
        int forceIndent = -1;
        char *yyt = YYTOKEN;
        SyckLevel *lvl = CURRENT_LEVEL();
        /* The indentation of the parent, from the indicator */
        int parentIndent = lvl->spaces;
        if ( lvl->status == syck_lvl_seq ||
             ( parentIndent == yyt - YYLINEPTR && lvl->status != syck_lvl_map ) )
        {
            parentIndent = ( lvl - 1 )->spaces;
        }
        if ( parser->lvl_idx == 2 && lvl->status == syck_lvl_doc )
        {
            parentIndent = -1;
        }

        switch ( *yyt )
        {
            case '|': blockType = BLOCK_LIT; break;
            case '>': blockType = BLOCK_FOLD; break;
            default: break;
        }

        while ( ++yyt <= YYCURSOR )
        {
            if ( *yyt == '-' )
            {
                nlDoWhat = NL_CHOMP;
            }
            else if ( *yyt == '+' )
            {
                nlDoWhat = NL_KEEP;
            }
            else if ( isdigit( (unsigned char)*yyt ) )
            {
                /* one digit from 1 to 9 */
                if ( ( forceIndent >= 0 || *yyt == '0' ) && version_ge( parser, 1, 1 ) )
                {
                    return YAML_INVALID;
                }
                if ( forceIndent < 0 )
                {
                    forceIndent = strtol( yyt, NULL, 10 );
                }
            }
        }
        return scan_block_scalar( parser, sycklval, blockType, nlDoWhat, forceIndent, parentIndent );
    }

    return 0;

}

static void
eat_comments( SyckParser *parser )
{
Comment:
    {
        YYTOKEN = YYCURSOR;

/*!re2c

( LF+ | NULL )      {   YYCURSOR = YYTOKEN;
                        return;
                    }

ANY                 {   goto Comment;
                    }

*/

    }

}

int
syckwrap(void)
{
    return 1;
}

void
syckerror( SyckParser *parser, const char *msg )
{
    if ( parser->error_handler == NULL )
        parser->error_handler = syck_default_error_handler;

    parser->root = parser->root_on_error;
    DPRINTF ((stderr, "DEBUG %s root=%lu\n", __FUNCTION__, parser->root));
    (parser->error_handler)(parser, msg);
}
