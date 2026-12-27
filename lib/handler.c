/*
 * handler.c
 *
 * $Author: why $
 * $Date: 2005/09/20 05:21:06 $
 *
 * Copyright (C) 2003 why the lucky stiff
 */

#include "syck.h"
#include <assert.h>
extern int syckdebug;

void
syck_set_debug( int level )
{
    syckdebug = level;
}

SYMID
syck_hdlr_add_node( SyckParser *p, SyckNode *n )
{
    SYMID id;

    if ( ! n->id ) 
    {
        n->id = (p->handler)( p, n );
    }
    id = n->id;

    if ( n->anchor == NULL )
    {
        syck_free_node( &n );
    }
    return id;
}

/* Free a replaced anchor node with the end of the document. An alias to it
   might still be on the stack of the grammar. */
static void
syck_hdlr_defer_free( SyckParser *p, SyckNode *n )
{
    if ( p->dead_nodes == NULL )
    {
        p->dead_nodes = st_init_numtable();
    }
    st_insert( p->dead_nodes, (st_data_t)n, (st_data_t)n );
}

/* Remove the node from the table, if it is there with its anchor */
static void
syck_hdlr_forget_anchor( st_table *table, SyckNode *n )
{
    SyckNode *old = NULL;
    char *key = (char *)n->anchor;

    if ( table != NULL && st_lookup( table, (st_data_t)key, (void *)&old ) && old == n )
    {
        st_delete( table, (void *)&key, (void *)&old );
    }
}

/* a must be freshly allocated, owned by the node (as n->anchor).
   n is owned by the parser, not the table.
   free any previous anchor.
 */
SyckNode *
syck_hdlr_add_anchor( SyckParser *p, char *a, SyckNode *n )
{
    SyckNode *ntmp = NULL;

    if (n->anchor) {
        DPRINTF((stderr, "DEBUG %s Free stale anchor '%s' in %p\n", __FUNCTION__, a, n));
        /* st_delete overwrites its key and value */
        syck_hdlr_forget_anchor( p->anchors, n );
        syck_hdlr_forget_anchor( p->bad_anchors, n );
        S_FREE(n->anchor);
    }
    n->anchor = a;
    DPRINTF((stderr, "DEBUG %s '%s'\n", __FUNCTION__, a));
    if ( p->bad_anchors != NULL )
    {
        SyckNode *bad;
        if ( st_lookup( p->bad_anchors, (st_data_t)a, (void *)&bad ) )
        {
            if ( n->kind != syck_str_kind )
            {
                n->id = bad->id;
                (p->handler)( p, n );
            }
        }
    }
    if ( p->anchors == NULL )
    {
        p->anchors = st_init_strtable();
    }
    assert(p->anchors != NULL);
    if ( st_lookup( p->anchors, (st_data_t)a, (void *)&ntmp ) )
    {
        if ( ntmp != (void *)1 && ntmp != n )
        {
            /* delete it with the key, which is its anchor */
            char *key = a;
            st_delete( p->anchors, (void *)&key, (void *)&ntmp );
            syck_hdlr_defer_free( p, ntmp );
        }
    }
    // this inserts not an numeric symid, but the pointer to the anchor
    st_insert( p->anchors, (st_data_t)a, (st_data_t)n );
    return n;
}

void
syck_hdlr_remove_anchor( SyckParser *p, char *a )
{
    char *atmp = a;
    SyckNode *ntmp;
    DPRINTF((stderr, "DEBUG %s '%s'\n", __FUNCTION__, a));
    if ( p->anchors == NULL )
    {
        p->anchors = st_init_strtable();
    }
    assert(p->anchors != NULL);
    if ( st_delete( p->anchors, (void *)&atmp, (void *)&ntmp ) )
    {
        DPRINTF(( stderr, "DEBUG Removed anchor '%s'\n", atmp ));
        if ( ntmp != (void *)1 )
        {
            syck_hdlr_defer_free( p, ntmp );
        }
    }
    st_insert( p->anchors, (st_data_t)a, (st_data_t)1 );
}

SyckNode *
syck_hdlr_get_anchor( SyckParser *p, char *a )
{
    SyckNode *n = NULL;

    DPRINTF((stderr, "DEBUG %s '%s'\n", __FUNCTION__, a));
    if ( p->anchors != NULL )
    {
        if ( st_lookup( p->anchors, (st_data_t)a, (void *)&n ) )
        {
            if ( n != (void *)1 )
            {
                S_FREE( a );
                return n;
            }
            else
            {
                if ( p->bad_anchors == NULL )
                {
                    p->bad_anchors = st_init_strtable();
                }
                assert(p->bad_anchors != NULL);
                if ( ! st_lookup( p->bad_anchors, (st_data_t)a, (void *)&n )
                     && p->bad_anchor_handler)
                {
                    n = (p->bad_anchor_handler)( p, a );
                    st_insert( p->bad_anchors, (st_data_t)a, (st_data_t)n );
                }
            }
        }
    }

    if ( n == NULL || n == (void *)1)
    {
        if (p->bad_anchor_handler)
            n = (p->bad_anchor_handler)( p, a );
        else {
            /* an alias without any anchor before */
            if ( p->bad_anchors == NULL )
            {
                p->bad_anchors = st_init_strtable();
            }
            /* the 2nd alias to it */
            n = NULL;
            if ( st_lookup( p->bad_anchors, (st_data_t)a, (void *)&n ) && n != NULL )
            {
                S_FREE( a );
                return n;
            }
            n = syck_new_str( "", scalar_plain );
            n->type_id = syck_taguri( YAML_DOMAIN, "null", 4 );
            n->anchor = a;
            DPRINTF(( stderr, "DEBUG Added empty node %p for anchor '%s'\n", n, a));
            st_insert( p->bad_anchors, (st_data_t)a, (st_data_t)n );
            return n;
        }
    }

    if ( n->anchor != NULL )
    {
        S_FREE( a );
    }
    else
    {
        n->anchor = a;
    }

    return n;
}

/*
 * The non-specific tag "!": a string since YAML 1.2, not resolved by its content.
 */
void
syck_set_nonspecific_tag( SyckParser *p, SyckNode *n )
{
    n->explicit_tag = 2;
    if ( n->kind == syck_str_kind && syck_parser_version_ge( p, 1, 2 ) )
    {
        if ( n->type_id != NULL )
        {
            S_FREE( n->type_id );
        }
        n->type_id = p->taguri_expansion == 1
            ? syck_taguri( YAML_DOMAIN, "str", 3 )
            : syck_strndup( "str", 3 );
    }
}

void
syck_add_transfer( char *uri, SyckNode *n, int taguri )
{
    if ( n->type_id != NULL )
    {
        S_FREE( n->type_id );
    }
    n->explicit_tag = 1;
    if ( taguri == 0 )
    {
        n->type_id = uri;
        return;
    }

    n->type_id = syck_type_id_to_uri( uri );
    S_FREE( uri );
}

char *
syck_xprivate( const char *type_id, int type_len )
{
    char *uri;
    if ( type_len < 0 )
        type_len = 0;
    uri = S_ALLOC_N( char, type_len + 14 );
    uri[0] = '\0';
    strcat( uri, "x-private:" );
    strncat( uri, type_id, type_len );
    return uri;
}

__attribute__malloc__
__attribute__warn_unused_result__
char *
syck_taguri( const char *domain, const char *type_id, int type_len )
{
    char *uri = S_ALLOC_N( char, strlen( domain ) + type_len + 14 );
    uri[0] = '\0';
    strcat( uri, "tag:" );
    strcat( uri, domain );
    strcat( uri, ":" );
    strncat( uri, type_id, type_len );
    return uri;
}

int 
syck_try_implicit( SHIM(SyckNode *n) )
{
    UNUSED(n);
    return 1;
}

