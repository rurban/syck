/*
 * bench-c.c - libsyck against libyaml: parse, load and roundtrip of YAML files
 *
 *   cc -O2 -o bench-c bench-c.c -lsyck -lyaml
 *   ./bench-c [-t seconds] [-r repeats] file.yaml ...
 *
 * parse      libsyck: syck_parse with a handler which keeps nothing
 *            libyaml: yaml_parser_parse, all events
 * load       libsyck: syck_parse with a handler which builds a tree
 *            libyaml: yaml_parser_load, all documents
 * roundtrip  load, and emit all documents into memory
 *
 * libyaml resolves no types, so parse and load run without the implicit
 * typing of libsyck. "syck+types" is with it. The roundtrip needs the types
 * to quote the strings.
 *
 * Before the timing the trees of both libraries are compared with a hash
 * over all nodes, and the emitted documents are loaded again: "verify".
 * Prints tab separated: file, bytes, op, impl, ms, MB/s.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <syck.h>
#include <yaml.h>

static double min_time = 0.3;
static int repeats = 5;

typedef struct {
    char *ptr;
    size_t len, capa;
} Buf;

static void
buf_add( Buf *b, const char *str, size_t len )
{
    if ( b->len + len + 1 > b->capa )
    {
        b->capa = ( b->len + len + 1 ) * 2;
        b->ptr = realloc( b->ptr, b->capa );
    }
    memcpy( b->ptr + b->len, str, len );
    b->len += len;
    b->ptr[b->len] = '\0';
}

/* FNV-1a over the nodes in document order */
typedef struct {
    unsigned long long hash;
    long nodes;
} Digest;

static void
digest_add( Digest *d, const void *ptr, size_t len )
{
    const unsigned char *p = ptr;
    while ( len-- )
    {
        d->hash = ( d->hash ^ *p++ ) * 1099511628211ULL;
    }
}

static void
digest_node( Digest *d, char kind, const char *str, long len )
{
    d->nodes++;
    digest_add( d, &kind, 1 );
    digest_add( d, &len, sizeof(len) );
    if ( str != NULL ) digest_add( d, str, len );
}

/*
 * libsyck
 */
typedef struct _bnode {
    char kind;          /* 's'calar, se'q', 'm'ap */
    long len;           /* of the scalar, or the number of kids */
    char *str;
    char *tag;
    struct _bnode **kids;
} BNode;

typedef struct {
    int errors;
    SYMID count;
} SyckState;

static void
syck_bench_error( SyckParser *p, const char *msg )
{
    (void)msg;
    ((SyckState *)p->bonus)->errors++;
}

static SYMID
syck_null_handler( SyckParser *p, SyckNode *n )
{
    (void)n;
    return ++((SyckState *)p->bonus)->count;
}

static SYMID
syck_tree_handler( SyckParser *p, SyckNode *n )
{
    long i;
    BNode *b = malloc( sizeof(BNode) );
    b->str = NULL;
    b->kids = NULL;
    b->tag = n->type_id ? strdup( n->type_id ) : NULL;
    switch ( n->kind )
    {
        case syck_seq_kind:
            b->kind = 'q';
            b->len = n->data.list->idx;
            b->kids = malloc( ( b->len + 1 ) * sizeof(BNode *) );
            for ( i = 0; i < b->len; i++ )
            {
                syck_lookup_sym( p, syck_seq_read( n, i ), (char **)&b->kids[i] );
            }
            break;
        case syck_map_kind:
            b->kind = 'm';
            b->len = n->data.pairs->idx * 2;
            b->kids = malloc( ( b->len + 1 ) * sizeof(BNode *) );
            for ( i = 0; i < n->data.pairs->idx; i++ )
            {
                syck_lookup_sym( p, syck_map_read( n, map_key, i ), (char **)&b->kids[i * 2] );
                syck_lookup_sym( p, syck_map_read( n, map_value, i ), (char **)&b->kids[i * 2 + 1] );
            }
            break;
        default:
            b->kind = 's';
            b->len = n->data.str->len;
            b->str = malloc( b->len + 1 );
            memcpy( b->str, n->data.str->ptr, b->len );
            b->str[b->len] = '\0';
            break;
    }
    return syck_add_sym( p, (char *)b );
}

static enum st_retval
syck_free_bnode( SHIM(const char *key), void *node, SHIM(void *arg) )
{
    BNode *b = node;
    (void)key; (void)arg;
    free( b->str );
    free( b->tag );
    free( b->kids );
    free( b );
    return ST_CONTINUE;
}

static void
syck_digest( Digest *d, const BNode *b, int depth )
{
    long i;
    digest_node( d, b->kind, b->str, b->len );
    if ( depth > 500 ) return;
    for ( i = 0; b->kids != NULL && i < b->len; i++ )
    {
        syck_digest( d, b->kids[i], depth + 1 );
    }
}

static void
syck_mark( SyckEmitter *e, BNode *b )
{
    long i;
    if ( b->kids == NULL ) return;
    /* seen before: an alias */
    if ( syck_emitter_mark_node( e, (st_data_t)b ) == 0 ) return;
    for ( i = 0; i < b->len; i++ )
    {
        syck_mark( e, b->kids[i] );
    }
}

static void
syck_bench_emitter( SyckEmitter *e, st_data_t data )
{
    long i;
    BNode *b = (BNode *)data;
    switch ( b->kind )
    {
        case 'q':
            syck_emit_seq( e, b->tag, seq_none );
            break;
        case 'm':
            syck_emit_map( e, b->tag, map_none );
            break;
        default:
            syck_emit_scalar( e, b->tag, scalar_none, 0, 0, 0, b->str, b->len );
            return;
    }
    for ( i = 0; i < b->len; i++ )
    {
        syck_emit_item( e, (st_data_t)b->kids[i] );
    }
    syck_emit_end( e );
}

static void
syck_bench_output( SyckEmitter *e, const char *str, long len )
{
    buf_add( (Buf *)e->bonus, str, len );
}

/* op: 'p'arse, 'l'oad, 'r'oundtrip. Returns 0 on errors */
static int
syck_run( const char *yaml, long len, int op, int typing, Digest *d, Buf *out )
{
    SyckState state = { 0, 0 };
    SyckParser *p = syck_new_parser();
    int docs = 0;

    syck_parser_str( p, (char *)yaml, len, NULL );
    syck_parser_handler( p, op == 'p' ? syck_null_handler : syck_tree_handler );
    syck_parser_error_handler( p, syck_bench_error );
    syck_parser_implicit_typing( p, typing );
    syck_parser_taguri_expansion( p, 1 );
    p->bonus = &state;

    while ( 1 )
    {
        BNode *root;
        SYMID id = syck_parse( p );
        if ( !id || p->eof == 1 || state.errors ) break;
        docs++;
        if ( op == 'p' ) continue;
        if ( !syck_lookup_sym( p, id, (char **)&root ) ) break;
        if ( d != NULL ) syck_digest( d, root, 0 );
        if ( op == 'r' )
        {
            SyckEmitter *e = syck_new_emitter();
            e->bonus = out;
            e->use_header = 1;
            syck_output_handler( e, syck_bench_output );
            syck_emitter_handler( e, syck_bench_emitter );
            syck_mark( e, root );
            syck_emit( e, (st_data_t)root );
            syck_emitter_flush( e, 0 );
            syck_free_emitter( e );
        }
    }
    if ( p->syms != NULL ) st_foreach( p->syms, syck_free_bnode, 0 );
    syck_free_parser( p );
    return state.errors ? 0 : docs;
}

/*
 * libyaml
 */
static void
libyaml_digest( Digest *d, yaml_document_t *doc, yaml_node_t *n, int depth )
{
    switch ( n->type )
    {
        case YAML_SEQUENCE_NODE:
        {
            yaml_node_item_t *i;
            digest_node( d, 'q', NULL, n->data.sequence.items.top - n->data.sequence.items.start );
            if ( depth > 500 ) return;
            for ( i = n->data.sequence.items.start; i < n->data.sequence.items.top; i++ )
            {
                libyaml_digest( d, doc, yaml_document_get_node( doc, *i ), depth + 1 );
            }
            break;
        }
        case YAML_MAPPING_NODE:
        {
            yaml_node_pair_t *i;
            digest_node( d, 'm', NULL, ( n->data.mapping.pairs.top - n->data.mapping.pairs.start ) * 2 );
            if ( depth > 500 ) return;
            for ( i = n->data.mapping.pairs.start; i < n->data.mapping.pairs.top; i++ )
            {
                libyaml_digest( d, doc, yaml_document_get_node( doc, i->key ), depth + 1 );
                libyaml_digest( d, doc, yaml_document_get_node( doc, i->value ), depth + 1 );
            }
            break;
        }
        default:
            digest_node( d, 's', (const char *)n->data.scalar.value, n->data.scalar.length );
            break;
    }
}

static int
libyaml_output( void *data, unsigned char *str, size_t len )
{
    buf_add( (Buf *)data, (const char *)str, len );
    return 1;
}

static int
libyaml_run( const char *yaml, long len, int op, Digest *d, Buf *out )
{
    yaml_parser_t p;
    yaml_emitter_t e;
    int docs = 0, ok = 1;

    yaml_parser_initialize( &p );
    yaml_parser_set_input_string( &p, (const unsigned char *)yaml, len );
    if ( op == 'p' )
    {
        yaml_event_t ev;
        int done = 0;
        while ( !done )
        {
            if ( !yaml_parser_parse( &p, &ev ) ) { ok = 0; break; }
            if ( ev.type == YAML_DOCUMENT_START_EVENT ) docs++;
            done = ( ev.type == YAML_STREAM_END_EVENT );
            yaml_event_delete( &ev );
        }
        yaml_parser_delete( &p );
        return ok ? docs : 0;
    }
    if ( op == 'r' )
    {
        yaml_emitter_initialize( &e );
        yaml_emitter_set_output( &e, libyaml_output, out );
        yaml_emitter_set_unicode( &e, 1 );
        yaml_emitter_open( &e );
    }
    while ( 1 )
    {
        yaml_document_t doc;
        yaml_node_t *root;
        if ( !yaml_parser_load( &p, &doc ) ) { ok = 0; break; }
        root = yaml_document_get_root_node( &doc );
        if ( root == NULL )
        {
            yaml_document_delete( &doc );
            break;
        }
        docs++;
        if ( d != NULL ) libyaml_digest( d, &doc, root, 0 );
        if ( op == 'r' )
        {
            /* deletes the document */
            if ( !yaml_emitter_dump( &e, &doc ) ) { ok = 0; break; }
        }
        else
        {
            yaml_document_delete( &doc );
        }
    }
    if ( op == 'r' )
    {
        yaml_emitter_close( &e );
        yaml_emitter_delete( &e );
    }
    yaml_parser_delete( &p );
    return ok ? docs : 0;
}

/*
 * Timing
 */
enum { SYCK, SYCK_TYPES, LIBYAML, IMPLS };
static const char *const impl_names[IMPLS] = { "syck", "syck+types", "libyaml" };

static int
run( int impl, const char *yaml, long len, int op, Digest *d, Buf *out )
{
    Buf tmp = { NULL, 0, 0 };
    int docs;
    if ( out == NULL ) out = &tmp;
    docs = impl == LIBYAML ? libyaml_run( yaml, len, op, d, out )
                           : syck_run( yaml, len, op, impl == SYCK_TYPES || op == 'r', d, out );
    free( tmp.ptr );
    return docs;
}

static double
now( void )
{
    struct timespec ts;
    clock_gettime( CLOCK_MONOTONIC, &ts );
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* the best time of one call, in seconds */
static double
bench( int impl, const char *yaml, long len, int op )
{
    double best = 1e30, t0, t;
    long n = 1, i;
    int r;

    /* as many calls as fill min_time */
    while ( 1 )
    {
        t0 = now();
        for ( i = 0; i < n; i++ ) run( impl, yaml, len, op, NULL, NULL );
        t = now() - t0;
        if ( t >= min_time / 4 ) break;
        n *= 2;
    }
    n = (long)( n * min_time / t ) + 1;
    for ( r = 0; r < repeats; r++ )
    {
        t0 = now();
        for ( i = 0; i < n; i++ ) run( impl, yaml, len, op, NULL, NULL );
        t = ( now() - t0 ) / n;
        if ( t < best ) best = t;
    }
    return best;
}

static const char *
base_name( const char *path )
{
    const char *p = strrchr( path, '/' );
    return p ? p + 1 : path;
}

static int
verify( const char *name, const char *yaml, long len )
{
    Digest ds = { 14695981039346656037ULL, 0 }, dy = ds, d2;
    Buf out = { NULL, 0, 0 };
    int docs_s, docs_y, ok = 1, impl;

    docs_s = run( SYCK, yaml, len, 'l', &ds, NULL );
    docs_y = run( LIBYAML, yaml, len, 'l', &dy, NULL );
    if ( !docs_s || !docs_y || docs_s != docs_y || ds.hash != dy.hash || ds.nodes != dy.nodes )
    {
        printf( "%s\t%ld\tverify\tFAIL: syck %d docs %ld nodes %016llx, libyaml %d docs %ld nodes %016llx\n",
                name, len, docs_s, ds.nodes, ds.hash, docs_y, dy.nodes, dy.hash );
        return 0;
    }
    /* each library loads its own output, as the same nodes */
    for ( impl = SYCK_TYPES; impl <= LIBYAML; impl++ )
    {
        out.len = 0;
        d2.hash = 14695981039346656037ULL;
        d2.nodes = 0;
        if ( !run( impl, yaml, len, 'r', NULL, &out ) ||
             !run( impl == LIBYAML ? LIBYAML : SYCK, out.ptr, out.len, 'l', &d2, NULL ) ||
             d2.hash != ds.hash )
        {
            printf( "%s\t%ld\tverify\tFAIL: %s does not load its %ld bytes of output as the same %ld nodes, but %ld\n",
                    name, len, impl_names[impl], (long)out.len, ds.nodes, d2.nodes );
            ok = 0;
        }
    }
    free( out.ptr );
    if ( ok )
    {
        printf( "%s\t%ld\tverify\tok: %d docs, %ld nodes\n", name, len, docs_s, ds.nodes );
    }
    return ok;
}

int
main( int argc, char **argv )
{
    static const struct { int op; const char *name; int impls[IMPLS]; } ops[] = {
        { 'p', "parse", { 1, 1, 1 } },
        { 'l', "load", { 1, 1, 1 } },
        { 'r', "roundtrip", { 0, 1, 1 } },
    };
    int a = 1, failed = 0;
    size_t o;

    while ( a + 1 < argc && argv[a][0] == '-' )
    {
        if ( argv[a][1] == 't' ) min_time = atof( argv[a + 1] );
        else if ( argv[a][1] == 'r' ) repeats = atoi( argv[a + 1] );
        a += 2;
    }
    for ( ; a < argc; a++ )
    {
        const char *name = base_name( argv[a] );
        FILE *fh = fopen( argv[a], "rb" );
        char *yaml;
        long len;
        int impl;

        if ( fh == NULL ) { perror( argv[a] ); return 1; }
        fseek( fh, 0, SEEK_END );
        len = ftell( fh );
        fseek( fh, 0, SEEK_SET );
        yaml = malloc( len + 1 );
        if ( fread( yaml, 1, len, fh ) != (size_t)len ) { perror( argv[a] ); return 1; }
        yaml[len] = '\0';
        fclose( fh );

        if ( !verify( name, yaml, len ) ) failed = 1;
        for ( o = 0; o < sizeof(ops) / sizeof(ops[0]); o++ )
        {
            for ( impl = 0; impl < IMPLS; impl++ )
            {
                double t;
                if ( !ops[o].impls[impl] ) continue;
                if ( !run( impl, yaml, len, ops[o].op, NULL, NULL ) )
                {
                    printf( "%s\t%ld\t%s\t%s\tERROR\n", name, len, ops[o].name, impl_names[impl] );
                    continue;
                }
                t = bench( impl, yaml, len, ops[o].op );
                printf( "%s\t%ld\t%s\t%s\t%.4f\t%.1f\n", name, len, ops[o].name, impl_names[impl],
                        t * 1e3, len / t / 1e6 );
                fflush( stdout );
            }
        }
        free( yaml );
    }
    return failed;
}
