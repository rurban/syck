/*
 * fuzz-yaml.c
 *
 * Fuzzing harness for the YAML parser. Loads all documents of the input,
 * and reads every node.
 *
 *   fuzz-yaml [FILE]       parses FILE or stdin
 *
 * With afl-cc it uses the persistent mode with shared memory testcases.
 * See the fuzz target in tests/Makefile.am.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "syck.h"

#ifdef __AFL_FUZZ_INIT
__AFL_FUZZ_INIT();
#endif

static int fuzz_errors;
static unsigned long fuzz_sum;

/* Touch all the data of a node, so that the sanitizers see invalid nodes. */
static SYMID
fuzz_handler( SyckParser *p, SyckNode *n )
{
    long i;
    (void)p;

    if ( n->type_id )
        fuzz_sum += strlen( n->type_id );
    if ( n->anchor )
        fuzz_sum += strlen( n->anchor );
    switch ( n->kind )
    {
        case syck_str_kind:
            for ( i = 0; i < n->data.str->len; i++ )
                fuzz_sum += (unsigned char)n->data.str->ptr[i];
            fuzz_sum += (unsigned long)n->data.str->style;
            break;

        case syck_seq_kind:
            for ( i = 0; i < n->data.list->idx; i++ )
                fuzz_sum += syck_seq_read( n, i );
            break;

        case syck_map_kind:
            for ( i = 0; i < n->data.pairs->idx; i++ )
            {
                fuzz_sum += syck_map_read( n, map_key, i );
                fuzz_sum += syck_map_read( n, map_value, i );
            }
            break;
    }
    /* any id, but 0 */
    return (SYMID)( fuzz_sum | 1 );
}

static void
fuzz_error_handler( SyckParser *p, const char *msg )
{
    (void)p;
    (void)msg;
    fuzz_errors++;
}

static void
fuzz_one( const unsigned char *data, size_t len )
{
    SyckParser *parser = syck_new_parser();
    /* the exact size, without a final \0, to detect overreads */
    char *buf = (char *)malloc( len ? len : 1 );

    if ( len )
        memcpy( buf, data, len );
    fuzz_errors = 0;
    fuzz_sum = 0;

    syck_parser_str( parser, buf, (long)len, NULL );
    syck_parser_handler( parser, fuzz_handler );
    syck_parser_error_handler( parser, fuzz_error_handler );
    syck_parser_implicit_typing( parser, 1 );
    syck_parser_taguri_expansion( parser, 1 );

    while ( !fuzz_errors )
    {
        syck_parse( parser );
        if ( parser->eof )
            break;
    }

    syck_free_parser( parser );
    free( buf );
}

int
main( int argc, char **argv )
{
#ifdef __AFL_FUZZ_TESTCASE_LEN
    unsigned char *afl_buf;

    (void)argc;
    (void)argv;
#ifdef __AFL_HAVE_MANUAL_CONTROL
    __AFL_INIT();
#endif
    /* must be after __AFL_INIT */
    afl_buf = __AFL_FUZZ_TESTCASE_BUF;
    while ( __AFL_LOOP( 10000 ) )
    {
        fuzz_one( afl_buf, (size_t)__AFL_FUZZ_TESTCASE_LEN );
    }
#else
    FILE *f = argc > 1 ? fopen( argv[1], "rb" ) : stdin;
    size_t len = 0, capa = 4096, got;
    unsigned char *data = (unsigned char *)malloc( capa );

    if ( !f )
    {
        perror( argv[1] );
        return 2;
    }
    while ( ( got = fread( data + len, 1, capa - len, f ) ) > 0 )
    {
        len += got;
        if ( len == capa )
        {
            capa *= 2;
            data = (unsigned char *)realloc( data, capa );
        }
    }
    if ( f != stdin )
        fclose( f );
    fuzz_one( data, len );
    free( data );
#endif
    return 0;
}
