/*
 * pyext.c
 *
 * The syck extension for Python 3.
 *
 * Copyright (C) 2003 why the lucky stiff
 * Copyright (C) 2026 Reini Urban
 */
#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <syck.h>

#define YAML_TAG(type) "tag:" YAML_DOMAIN ":" type

static PyObject *SyckError;

/*
 * The parser table has only borrowed references. The list owns all
 * loaded objects, until the document is returned.
 */
struct parser_xtra {
    PyObject *objects;
};

/* The output buffer of the emitter, and the ids of the marked collections */
struct emitter_xtra {
    char *buf;
    size_t len, capa;
    PyObject *seen;
};

static PyObject *
py_syck_str( const SyckNode *n )
{
    return PyUnicode_DecodeUTF8( n->data.str->ptr, n->data.str->len, "surrogateescape" );
}

/*
 * The base 60 ints and floats of YAML 1.0 and 1.1, as 1:30 or 1:30.5
 */
static PyObject *
py_syck_base60( const SyckNode *n, int is_float )
{
    const char *ptr = n->data.str->ptr;
    double total = 0.0;
    int negative = 0;

    if ( *ptr == '-' || *ptr == '+' )
    {
        negative = ( *ptr == '-' );
        ptr++;
    }
    while ( 1 )
    {
        char *end;
        total = total * 60.0 + strtod( ptr, &end );
        if ( *end != ':' )
            break;
        ptr = end + 1;
    }
    if ( negative )
        total = -total;
    if ( is_float )
        return PyFloat_FromDouble( total );
    return PyLong_FromDouble( total );
}

/*
 * The types of yaml.org
 */
static PyObject *
py_syck_scalar( SyckNode *n )
{
    const char *type_id = n->type_id;
    PyObject *o = NULL;

    if ( type_id == NULL || strcmp( type_id, "str" ) == 0 )
    {
        return py_syck_str( n );
    }
    else if ( strcmp( type_id, "null" ) == 0 )
    {
        Py_RETURN_NONE;
    }
    else if ( strcmp( type_id, "bool#yes" ) == 0 )
    {
        Py_RETURN_TRUE;
    }
    else if ( strcmp( type_id, "bool#no" ) == 0 )
    {
        Py_RETURN_FALSE;
    }
    else if ( strcmp( type_id, "binary" ) == 0 )
    {
        PyObject *binascii = PyImport_ImportModule( "binascii" );
        if ( binascii == NULL )
            return NULL;
        o = PyObject_CallMethod( binascii, "a2b_base64", "y#",
                                 n->data.str->ptr, (Py_ssize_t)n->data.str->len );
        Py_DECREF( binascii );
        return o;
    }
    else if ( strcmp( type_id, "int#base60" ) == 0 )
    {
        syck_str_blow_away_commas( n );
        return py_syck_base60( n, 0 );
    }
    else if ( strncmp( type_id, "int", 3 ) == 0 )
    {
        int base = 10;
        if ( strcmp( type_id, "int#hex" ) == 0 )
            base = 16;
        else if ( strcmp( type_id, "int#oct" ) == 0 )
            base = 8;
        syck_str_blow_away_commas( n );
        o = PyLong_FromString( n->data.str->ptr, NULL, base );
    }
    else if ( strcmp( type_id, "float#nan" ) == 0 )
    {
        return PyFloat_FromDouble( Py_NAN );
    }
    else if ( strcmp( type_id, "float#inf" ) == 0 )
    {
        return PyFloat_FromDouble( Py_HUGE_VAL );
    }
    else if ( strcmp( type_id, "float#neginf" ) == 0 )
    {
        return PyFloat_FromDouble( -Py_HUGE_VAL );
    }
    else if ( strcmp( type_id, "float#base60" ) == 0 )
    {
        syck_str_blow_away_commas( n );
        return py_syck_base60( n, 1 );
    }
    else if ( strncmp( type_id, "float", 5 ) == 0 )
    {
        double d;
        syck_str_blow_away_commas( n );
        d = PyOS_string_to_double( n->data.str->ptr, NULL, NULL );
        if ( d != -1.0 || !PyErr_Occurred() )
            return PyFloat_FromDouble( d );
    }
    else
    {
        /* timestamps, merge and default keys, and all other tags */
        return py_syck_str( n );
    }

    /* an explicit tag, which does not match the value */
    if ( o == NULL && PyErr_ExceptionMatches( PyExc_ValueError ) )
    {
        PyErr_Clear();
        return py_syck_str( n );
    }
    return o;
}

/* A borrowed reference */
static PyObject *
py_syck_lookup( SyckParser *p, SYMID oid )
{
    PyObject *o = NULL;
    if ( !syck_lookup_sym( p, oid, (char **)&o ) || o == NULL )
        return Py_None;
    return o;
}

static SYMID
py_syck_load_handler( SyckParser *p, SyckNode *n )
{
    struct parser_xtra *xtra = (struct parser_xtra *)p->bonus;
    PyObject *o = NULL;
    long i;

    switch ( n->kind )
    {
        case syck_str_kind:
            o = py_syck_scalar( n );
            break;

        case syck_seq_kind:
            o = PyList_New( n->data.list->idx );
            for ( i = 0; o != NULL && i < n->data.list->idx; i++ )
            {
                PyObject *item = py_syck_lookup( p, syck_seq_read( n, i ) );
                Py_INCREF( item );
                PyList_SET_ITEM( o, i, item );
            }
            break;

        case syck_map_kind:
            o = PyDict_New();
            for ( i = 0; o != NULL && i < n->data.pairs->idx; i++ )
            {
                PyObject *key = py_syck_lookup( p, syck_map_read( n, map_key, i ) );
                PyObject *value = py_syck_lookup( p, syck_map_read( n, map_value, i ) );
                /* a sequence or mapping as key is not hashable */
                if ( PyDict_SetItem( o, key, value ) < 0 )
                    break;
            }
            break;

        default:
            break;
    }

    /* The exception is raised after the parser returned */
    if ( o == NULL )
    {
        o = Py_None;
        Py_INCREF( o );
    }
    if ( PyList_Append( xtra->objects, o ) < 0 )
    {
        Py_DECREF( o );
        return 0;
    }
    Py_DECREF( o );
    return syck_add_sym( p, (char *)o );
}

static void
py_syck_error_handler( SyckParser *p, const char *msg )
{
    if ( !PyErr_Occurred() )
    {
        PyErr_Format( SyckError, "%s at line %d, column %ld", msg,
                      p->linect + 1, (long)( p->cursor - p->lineptr ) );
    }
}

/*
 * Parses the first or all documents of a str or bytes.
 */
static PyObject *
py_syck_load_docs( PyObject *args, PyObject *kwargs, int all )
{
    static char *kwlist[] = { "source", "implicit_typing", "version", NULL };
    PyObject *source, *result = NULL;
    int implicit_typing = 1;
    int major = SYCK_YAML_MAJOR, minor = SYCK_YAML_MINOR;
    const char *yaml;
    Py_ssize_t len;
    struct parser_xtra xtra;
    SyckParser *parser;

    if ( !PyArg_ParseTupleAndKeywords( args, kwargs, "O|$p(ii)", kwlist,
                                       &source, &implicit_typing, &major, &minor ) )
        return NULL;

    if ( PyUnicode_Check( source ) )
    {
        yaml = PyUnicode_AsUTF8AndSize( source, &len );
        if ( yaml == NULL )
            return NULL;
    }
    else if ( PyBytes_Check( source ) )
    {
        yaml = PyBytes_AS_STRING( source );
        len = PyBytes_GET_SIZE( source );
    }
    else
    {
        PyErr_Format( PyExc_TypeError, "source must be str or bytes, not %.100s",
                      Py_TYPE( source )->tp_name );
        return NULL;
    }

    xtra.objects = PyList_New( 0 );
    if ( xtra.objects == NULL )
        return NULL;
    if ( all )
    {
        result = PyList_New( 0 );
        if ( result == NULL )
        {
            Py_DECREF( xtra.objects );
            return NULL;
        }
    }

    parser = syck_new_parser();
    parser->bonus = &xtra;
    /* the parser does not change the source */
    syck_parser_str( parser, (char *)yaml, (long)len, NULL );
    syck_parser_set_default_version( parser, major, minor );
    syck_parser_handler( parser, py_syck_load_handler );
    syck_parser_error_handler( parser, py_syck_error_handler );
    syck_parser_implicit_typing( parser, implicit_typing );
    syck_parser_taguri_expansion( parser, 0 );

    while ( 1 )
    {
        SYMID v = syck_parse( parser );
        PyObject *doc;

        if ( PyErr_Occurred() || parser->eof )
            break;
        if ( !v )
        {
            PyErr_SetString( SyckError, "syntax error" );
            break;
        }
        doc = py_syck_lookup( parser, v );
        if ( !all )
        {
            Py_INCREF( doc );
            result = doc;
            break;
        }
        if ( PyList_Append( result, doc ) < 0 )
            break;
    }

    syck_free_parser( parser );
    Py_DECREF( xtra.objects );
    if ( PyErr_Occurred() )
    {
        Py_XDECREF( result );
        return NULL;
    }
    /* an empty stream */
    if ( result == NULL )
        Py_RETURN_NONE;
    return result;
}

static PyObject *
py_syck_load( PyObject *self, PyObject *args, PyObject *kwargs )
{
    (void)self;
    return py_syck_load_docs( args, kwargs, 0 );
}

static PyObject *
py_syck_load_documents( PyObject *self, PyObject *args, PyObject *kwargs )
{
    (void)self;
    return py_syck_load_docs( args, kwargs, 1 );
}

static int
py_syck_is_collection( PyObject *o )
{
    return PyList_Check( o ) || PyTuple_Check( o ) || PyDict_Check( o );
}

/*
 * Marks all collections, to emit an anchor and aliases for the ones which
 * are used more than once.
 */
static int
py_syck_mark( SyckEmitter *e, PyObject *o )
{
    struct emitter_xtra *xtra = (struct emitter_xtra *)e->bonus;
    PyObject *id;
    Py_ssize_t i;
    int seen, rc = 0;

    if ( !py_syck_is_collection( o ) )
        return 0;

    id = PyLong_FromVoidPtr( o );
    if ( id == NULL )
        return -1;
    seen = PySet_Contains( xtra->seen, id );
    if ( seen == 0 )
        seen = PySet_Add( xtra->seen, id );
    else if ( seen == 1 )
        /* used again, as its items */
        syck_emitter_mark_node( e, (st_data_t)o );
    Py_DECREF( id );
    if ( seen != 0 )
        return seen < 0 ? -1 : 0;
    syck_emitter_mark_node( e, (st_data_t)o );

    if ( Py_EnterRecursiveCall( " while dumping a YAML document" ) )
        return -1;
    if ( PyDict_Check( o ) )
    {
        PyObject *key, *value;
        i = 0;
        while ( rc == 0 && PyDict_Next( o, &i, &key, &value ) )
        {
            if ( py_syck_mark( e, key ) < 0 || py_syck_mark( e, value ) < 0 )
                rc = -1;
        }
    }
    else
    {
        for ( i = 0; rc == 0 && i < PySequence_Fast_GET_SIZE( o ); i++ )
        {
            if ( py_syck_mark( e, PySequence_Fast_GET_ITEM( o, i ) ) < 0 )
                rc = -1;
        }
    }
    Py_LeaveRecursiveCall();
    return rc;
}

static void
py_syck_emit_str( SyckEmitter *e, const char *tag, PyObject *str )
{
    Py_ssize_t len;
    const char *utf8 = str ? PyUnicode_AsUTF8AndSize( str, &len ) : NULL;
    /* The exception is raised after the emitter returned */
    if ( utf8 == NULL )
    {
        syck_emit_scalar( e, YAML_TAG("null"), scalar_none, 0, 0, 0, "~", 1 );
        return;
    }
    syck_emit_scalar( e, tag, scalar_none, 0, 0, 0, utf8, (long)len );
}

static void
py_syck_emitter_handler( SyckEmitter *e, st_data_t data )
{
    PyObject *o = (PyObject *)data;
    PyObject *str;
    Py_ssize_t i;

    if ( o == Py_None )
    {
        syck_emit_scalar( e, YAML_TAG("null"), scalar_none, 0, 0, 0, "~", 1 );
    }
    else if ( PyBool_Check( o ) )
    {
        if ( o == Py_True )
            syck_emit_scalar( e, YAML_TAG("bool"), scalar_none, 0, 0, 0, "true", 4 );
        else
            syck_emit_scalar( e, YAML_TAG("bool"), scalar_none, 0, 0, 0, "false", 5 );
    }
    else if ( PyLong_Check( o ) )
    {
        str = PyObject_Str( o );
        py_syck_emit_str( e, YAML_TAG("int"), str );
        Py_XDECREF( str );
    }
    else if ( PyFloat_Check( o ) )
    {
        double d = PyFloat_AS_DOUBLE( o );
        if ( isnan( d ) )
            syck_emit_scalar( e, YAML_TAG("float"), scalar_none, 0, 0, 0, ".nan", 4 );
        else if ( isinf( d ) && d > 0 )
            syck_emit_scalar( e, YAML_TAG("float"), scalar_none, 0, 0, 0, ".inf", 4 );
        else if ( isinf( d ) )
            syck_emit_scalar( e, YAML_TAG("float"), scalar_none, 0, 0, 0, "-.inf", 5 );
        else
        {
            str = PyObject_Repr( o );
            py_syck_emit_str( e, YAML_TAG("float"), str );
            Py_XDECREF( str );
        }
    }
    else if ( PyUnicode_Check( o ) )
    {
        py_syck_emit_str( e, YAML_TAG("str"), o );
    }
    else if ( PyBytes_Check( o ) )
    {
        PyObject *binascii = PyImport_ImportModule( "binascii" );
        PyObject *base64 = NULL;
        str = NULL;
        if ( binascii != NULL )
        {
            base64 = PyObject_CallMethod( binascii, "b2a_base64", "O", o );
            Py_DECREF( binascii );
        }
        if ( base64 != NULL )
        {
            str = PyUnicode_FromEncodedObject( base64, "ascii", "strict" );
            Py_DECREF( base64 );
        }
        py_syck_emit_str( e, YAML_TAG("binary"), str );
        Py_XDECREF( str );
    }
    else if ( PyDict_Check( o ) )
    {
        PyObject *key, *value;
        PyObject *keys = NULL;

        syck_emit_map( e, NULL, map_none );
        if ( e->sort_keys )
        {
            keys = PyDict_Keys( o );
            if ( keys != NULL && PyList_Sort( keys ) < 0 )
            {
                Py_CLEAR( keys );
            }
        }
        if ( keys != NULL )
        {
            for ( i = 0; i < PyList_GET_SIZE( keys ); i++ )
            {
                key = PyList_GET_ITEM( keys, i );
                value = PyDict_GetItemWithError( o, key );
                syck_emit_item( e, (st_data_t)key );
                syck_emit_item( e, (st_data_t)( value ? value : Py_None ) );
            }
            Py_DECREF( keys );
        }
        else if ( !PyErr_Occurred() )
        {
            i = 0;
            while ( PyDict_Next( o, &i, &key, &value ) )
            {
                syck_emit_item( e, (st_data_t)key );
                syck_emit_item( e, (st_data_t)value );
            }
        }
        syck_emit_end( e );
    }
    else if ( PyList_Check( o ) || PyTuple_Check( o ) )
    {
        syck_emit_seq( e, NULL, seq_none );
        for ( i = 0; i < PySequence_Fast_GET_SIZE( o ); i++ )
        {
            syck_emit_item( e, (st_data_t)PySequence_Fast_GET_ITEM( o, i ) );
        }
        syck_emit_end( e );
    }
    else
    {
        if ( !PyErr_Occurred() )
        {
            PyErr_Format( PyExc_TypeError, "cannot dump %.100s objects",
                          Py_TYPE( o )->tp_name );
        }
        syck_emit_scalar( e, YAML_TAG("null"), scalar_none, 0, 0, 0, "~", 1 );
    }
}

static void
py_syck_output_handler( SyckEmitter *e, const char *str, long len )
{
    struct emitter_xtra *xtra = (struct emitter_xtra *)e->bonus;
    if ( xtra->len + (size_t)len > xtra->capa )
    {
        xtra->capa = ( xtra->len + (size_t)len ) * 2;
        S_REALLOC_N( xtra->buf, char, xtra->capa );
    }
    memcpy( xtra->buf + xtra->len, str, (size_t)len );
    xtra->len += (size_t)len;
}

static PyObject *
py_syck_dump( PyObject *self, PyObject *args, PyObject *kwargs )
{
    static char *kwlist[] = { "object", "headless", "sort_keys", "version", NULL };
    PyObject *o, *result = NULL;
    int headless = 0, sort_keys = 0;
    int major = SYCK_YAML_MAJOR, minor = SYCK_YAML_MINOR;
    struct emitter_xtra xtra = { NULL, 0, 0, NULL };
    SyckEmitter *emitter;
    (void)self;

    if ( !PyArg_ParseTupleAndKeywords( args, kwargs, "O|$pp(ii)", kwlist,
                                       &o, &headless, &sort_keys, &major, &minor ) )
        return NULL;

    xtra.seen = PySet_New( NULL );
    if ( xtra.seen == NULL )
        return NULL;
    emitter = syck_new_emitter();
    emitter->bonus = &xtra;
    emitter->headless = headless;
    emitter->sort_keys = sort_keys;
    syck_emitter_set_default_version( emitter, major, minor );
    syck_emitter_handler( emitter, py_syck_emitter_handler );
    syck_output_handler( emitter, py_syck_output_handler );

    if ( py_syck_mark( emitter, o ) == 0 )
    {
        syck_emit( emitter, (st_data_t)o );
        syck_emitter_flush( emitter, 0 );
    }
    syck_free_emitter( emitter );
    Py_DECREF( xtra.seen );

    if ( !PyErr_Occurred() )
    {
        result = PyUnicode_DecodeUTF8( xtra.buf ? xtra.buf : "", (Py_ssize_t)xtra.len,
                                       "surrogateescape" );
    }
    free( xtra.buf );
    return result;
}

static PyMethodDef SyckMethods[] = {
    { "load", (PyCFunction)(void (*)(void))py_syck_load, METH_VARARGS | METH_KEYWORDS,
      "load(source, *, implicit_typing=True, version=(1, 2))\n--\n\n"
      "Load the first document of a YAML str or bytes.\n"
      "The version is the YAML version without a %YAML directive.\n"
      "Use (1, 1) or (1, 0) for the old implicit types." },
    { "load_documents", (PyCFunction)(void (*)(void))py_syck_load_documents,
      METH_VARARGS | METH_KEYWORDS,
      "load_documents(source, *, implicit_typing=True, version=(1, 2))\n--\n\n"
      "Load all documents of a YAML str or bytes as list." },
    { "dump", (PyCFunction)(void (*)(void))py_syck_dump, METH_VARARGS | METH_KEYWORDS,
      "dump(object, *, headless=False, sort_keys=False, version=(1, 2))\n--\n\n"
      "Dump the object as YAML document." },
    { NULL, NULL, 0, NULL }
};

static struct PyModuleDef syckmodule = {
    PyModuleDef_HEAD_INIT,
    "syck",
    "YAML loader and dumper with libsyck.",
    -1,
    SyckMethods,
    NULL, NULL, NULL, NULL
};

PyMODINIT_FUNC
PyInit_syck( void )
{
    PyObject *m = PyModule_Create( &syckmodule );
    if ( m == NULL )
        return NULL;

    SyckError = PyErr_NewException( "syck.error", PyExc_ValueError, NULL );
    if ( SyckError == NULL || PyModule_AddObject( m, "error", SyckError ) < 0 )
    {
        Py_XDECREF( SyckError );
        Py_DECREF( m );
        return NULL;
    }
    if ( PyModule_AddStringConstant( m, "__version__", SYCK_VERSION ) < 0 )
    {
        Py_DECREF( m );
        return NULL;
    }
    return m;
}
