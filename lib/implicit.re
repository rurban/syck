/*
 * implicit.re
 *
 * $Author: why $
 * $Date: 2005/11/13 23:43:56 $
 *
 * Copyright (C) 2003 why the lucky stiff
 */

#include "syck.h"
#include <string.h>

#define YYCTYPE     char
#define YYCURSOR    cursor
#define YYMARKER    marker
#define YYLIMIT     limit
#define YYFILL(n)   {}

static const char *syck_match_implicit11( const char *str, size_t len );
static const char *syck_match_implicit12( const char *str, size_t len );

void
try_tag_implicit( const SyckParser *p, SyckNode *n )
{
    const char *tid = "";
    const int taguri = p->taguri_expansion;
    switch ( n->kind )
    {
        case syck_str_kind:
            /* the %YAML directive of the document overrides the default */
            if ( p->version_major || p->version_minor )
            {
                tid = syck_match_implicit_version( n->data.str->ptr, n->data.str->len,
                                                   p->version_major, p->version_minor );
            }
            else
            {
                tid = syck_match_implicit_version( n->data.str->ptr, n->data.str->len,
                                                   p->default_major, p->default_minor );
            }
            break;

        case syck_seq_kind:
            tid = "seq";
            break;

        case syck_map_kind:
            tid = "map";
            break;

        default:
            break;
    }
    if ( n->type_id != NULL ) {
       S_FREE( n->type_id );
    }
    if ( taguri == 1 )
    {
        n->type_id = syck_taguri( YAML_DOMAIN, tid, strlen( tid ) );
    } else {
        n->type_id = syck_strndup( tid, strlen( tid ) );
    }
}

/*
 * The implicit type of a plain scalar with the latest YAML version.
 */
const char *syck_match_implicit( const char *str, size_t len )
{
    return syck_match_implicit_version( str, len, SYCK_YAML_MAJOR, SYCK_YAML_MINOR );
}

/*
 * The implicit type of a plain scalar with the given YAML version.
 * YAML 1.2 changed the types to its core schema.
 */
const char *syck_match_implicit_version( const char *str, size_t len, int major, int minor )
{
    if ( major < 1 || ( major == 1 && minor < 2 ) )
    {
        return syck_match_implicit11( str, len );
    }
    return syck_match_implicit12( str, len );
}

/*
 * The types of YAML 1.0 and 1.1.
 */
static const char *syck_match_implicit11( const char *str, size_t len )
{
    char *marker;
    char *cursor = (char *)str;
    const char *limit = str + len;

/*!re2c

NULL = [\000] ;
ANY = [\001-\377] ;
DIGIT = [0-9] ;
DIGITSC = [0-9,] ;
DIGITSP = [0-9.] ;
YEAR = DIGIT DIGIT DIGIT DIGIT ;
MON = DIGIT DIGIT ;
SIGN = [-+] ;
HEX = [0-9a-fA-F,] ;
OCT = [0-7,] ;
INTHEX = SIGN? "0x" HEX+ ;
INTOCT = SIGN? "0" OCT+ ;
INTHEX12 = "0x" [0-9a-fA-F]+ ;
INTOCT12 = "0o" [0-7]+ ;
INT12 = SIGN? DIGIT+ ;
FLOATFIX12 = SIGN? ( "." DIGIT+ | DIGIT+ "." DIGIT* ) ;
FLOATEXP12 = SIGN? ( "." DIGIT+ | DIGIT+ ( "." DIGIT* )? ) [eE] SIGN? DIGIT+ ;
INTSIXTY = SIGN? DIGIT DIGITSC* ( ":" [0-5]? DIGIT )+ ;
INTCANON = SIGN? ( "0" | [1-9] DIGITSC* ) ;
FLOATFIX = SIGN? DIGIT DIGITSC* "." DIGITSC* ;
FLOATEXP = SIGN? DIGIT DIGITSC* "." DIGITSP* [eE] SIGN DIGIT+ ;
FLOATSIXTY = SIGN? DIGIT DIGITSC* ( ":" [0-5]? DIGIT )+ "." DIGITSC* ;
INF = ( "inf" | "Inf" | "INF" ) ;
FLOATINF = [+]? "." INF ;
FLOATNEGINF = [-] "." INF ;
FLOATNAN = "." ( "nan" | "NaN" | "NAN" ) ;
NULLTYPE = ( "~" | "null" | "Null" | "NULL" )? ;
BOOLYES12 = ( "true" | "True" | "TRUE" ) ;
BOOLYES = ( "yes" | "Yes" | "YES" | "true" | "True" | "TRUE" | "on" | "On" | "ON" ) ;
BOOLNO12 = ( "false" | "False" | "FALSE" ) ;
BOOLNO = ( "no" | "No" | "NO" | "false" | "False" | "FALSE" | "off" | "Off" | "OFF" ) ;
TIMEZ = ( "Z" | [-+] DIGIT DIGIT ( ":" DIGIT DIGIT )? ) ;
TIMEYMD = YEAR "-" MON "-" MON ;
TIMEISO = YEAR "-" MON "-" MON [Tt] MON ":" MON ":" MON ( "." DIGIT* )? TIMEZ ;
TIMESPACED = YEAR "-" MON "-" MON [ \t]+ MON ":" MON ":" MON ( "." DIGIT* )? [ \t]+ TIMEZ ;
TIMECANON = YEAR "-" MON "-" MON "T" MON ":" MON ":" MON ( "." DIGIT* [1-9]+ )? "Z" ;
MERGE = "<<" ;
DEFAULTKEY = "=" ;

NULLTYPE NULL       {   return "null"; }
BOOLYES NULL        {   return "bool#yes"; }
BOOLNO NULL         {   return "bool#no"; }
[yY] NULL           {   /* as with YAML.pm */
#ifdef PERL
                        return "bool#yes";
#else
                        return "str";
#endif
                    }
[nN] NULL           {
#ifdef PERL
                        return "bool#no";
#else
                        return "str";
#endif
                    }
INTHEX NULL         {   return "int#hex"; }
INTOCT NULL         {   return "int#oct"; }
INTSIXTY NULL       {   return "int#base60"; }
INTCANON NULL       {   return "int"; }
FLOATFIX NULL       {   return "float#fix"; }
FLOATEXP NULL       {   return "float#exp"; }
FLOATSIXTY NULL     {   return "float#base60"; }
FLOATINF NULL       {   return "float#inf"; }
FLOATNEGINF NULL    {   return "float#neginf"; }
FLOATNAN NULL       {   return "float#nan"; }
TIMEYMD NULL        {   return "timestamp#ymd"; }
TIMEISO NULL        {   return "timestamp#iso8601"; }
TIMESPACED NULL     {   return "timestamp#spaced"; }
TIMECANON NULL      {   return "timestamp"; }
DEFAULTKEY NULL     {   return "default"; }
MERGE NULL          {   return "merge"; }
ANY                 {   return "str"; }

*/

}

/*
 * The YAML 1.2 core schema.
 * Only true and false are bools, octals need the 0o prefix. No ints or floats
 * with base 60 or commas, no timestamps, no merge and default keys.
 * See https://yaml.org/spec/1.2.2/#103-core-schema
 */
static const char *syck_match_implicit12( const char *str, size_t len )
{
    char *marker;
    char *cursor = (char *)str;
    const char *limit = str + len;

/*!re2c

NULLTYPE NULL       {   return "null"; }
BOOLYES12 NULL      {   return "bool#yes"; }
BOOLNO12 NULL       {   return "bool#no"; }
INTHEX12 NULL       {   return "int#hex"; }
INTOCT12 NULL       {   return "int#oct"; }
INT12 NULL          {   return "int"; }
FLOATFIX12 NULL     {   return "float#fix"; }
FLOATEXP12 NULL     {   return "float#exp"; }
FLOATINF NULL       {   return "float#inf"; }
FLOATNEGINF NULL    {   return "float#neginf"; }
FLOATNAN NULL       {   return "float#nan"; }
ANY                 {   return "str"; }

*/

}

/* Remove ending fragment and compare types */
int
syck_tagcmp( const char *tag1, const char *tag2 )
{
    if ( tag1 == tag2 ) return 1;
    if ( tag1 == NULL || tag2 == NULL ) return 0;
    else {
        int i;
        char *othorpe;
        char *tmp1 = syck_strndup( tag1, strlen( tag1 ) );
        char *tmp2 = syck_strndup( tag2, strlen( tag2 ) );
        othorpe = strstr( tmp1, "#" );
        if ( othorpe != NULL ) {
            othorpe[0] = '\0';
        }
        othorpe = strstr( tmp2, "#" );
        if ( othorpe != NULL ) {
            othorpe[0] = '\0';
        }
        i = strcmp( tmp1, tmp2 );
        S_FREE( tmp1 ); S_FREE( tmp2 );
        return i;
    }
}

char *
syck_type_id_to_uri( char *type_id )
{
    char *cursor, *limit, *marker = NULL;

    cursor = type_id;
    limit = type_id + strlen( type_id );

/*!re2c

TAG = "tag" ;
XPRIVATE = "x-private" ;
WD = [A-Za-z0-9_] ;
WDD = [A-Za-z0-9_-] ;
DNSCOMPRE = WD ( WDD* WD )? ;
DNSNAMERE = ( ( DNSCOMPRE "." )+ DNSCOMPRE | DNSCOMPRE ) ;
TAGDATE = YEAR ( "-" MON )? ( "-" MON )? ;

TAG ":" DNSNAMERE "," TAGDATE ":"    {   return syck_strndup( type_id, strlen( type_id ) ); }

XPRIVATE ":"    {   return syck_strndup( type_id, strlen( type_id ) ); }

"!str"          {   return syck_taguri( YAML_DOMAIN, "str", 5 ); }
"!int"          {   return syck_taguri( YAML_DOMAIN, "int", 5 ); }
"!seq"          {   return syck_taguri( YAML_DOMAIN, "seq", 5 ); }
"!map"          {   return syck_taguri( YAML_DOMAIN, "map", 5 ); }
"!bool"         {   return syck_taguri( YAML_DOMAIN, "bool", 6 ); }
"!null"         {   return syck_taguri( YAML_DOMAIN, "null", 6 ); }
"!float"        {   return syck_taguri( YAML_DOMAIN, "float", 7 ); }

"!!str"         {   return syck_taguri( YAML_DOMAIN, "str", 5 ); }
"!!int"         {   return syck_taguri( YAML_DOMAIN, "int", 5 ); }
"!!seq"         {   return syck_taguri( YAML_DOMAIN, "seq", 5 ); }
"!!map"         {   return syck_taguri( YAML_DOMAIN, "map", 5 ); }
"!!bool"        {   return syck_taguri( YAML_DOMAIN, "bool", 6 ); }
"!!null"        {   return syck_taguri( YAML_DOMAIN, "null", 6 ); }
"!!float"       {   return syck_taguri( YAML_DOMAIN, "float", 7 ); }

"!"             {   return syck_xprivate( type_id + 1, strlen( type_id ) - 1 ); }

DNSNAMERE "/"   {   char *domain = S_ALLOC_N( char, ( YYCURSOR - type_id ) + 15 );
                    char *uri;

                    domain[0] = '\0';
                    strncat( domain, type_id, ( YYCURSOR - type_id ) - 1 );
                    strcat( domain, "." );
                    strcat( domain, YAML_DOMAIN );
                    uri = syck_taguri( domain, YYCURSOR, YYLIMIT - YYCURSOR );

                    S_FREE( domain );
                    return uri;
                }

DNSNAMERE "," TAGDATE "/"  {   char *domain = S_ALLOC_N( char, YYCURSOR - type_id );
                               char *uri;

                               domain[0] = '\0';
                               strncat( domain, type_id, ( YYCURSOR - type_id ) - 1 );
                               uri = syck_taguri( domain, YYCURSOR, YYLIMIT - YYCURSOR );

                               S_FREE( domain );
                               return uri;
                            }

ANY             {   return syck_taguri( YAML_DOMAIN, type_id, strlen( type_id ) ); }

*/

}
