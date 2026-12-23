/* This is a public domain general purpose hash table package written by Peter Moore @ UCB. */

/* @(#) st.h 5.1 89/12/14 */

#ifndef ST_INCLUDED
#define ST_INCLUDED

typedef struct st_table st_table;

struct st_hash_type {
    int (*compare)(const void * _x, const void * _y);
    int (*hash)(const void * _n);
};

struct st_table {
    struct st_hash_type *type;
    int num_bins;
    int num_entries;
    struct st_table_entry **bins;
};

enum st_retval {ST_CONTINUE, ST_STOP, ST_DELETE};

#define st_is_member(table,key) st_lookup(table,key,(char **)0)

/*
 * The symbol table is part of the libsyck API, e.g. for the parser->syms.
 * syck.h defines the EXPORT.
 */
#ifndef EXPORT
# define EXPORT
#endif

EXPORT st_table *st_init_table(struct st_hash_type *type);
EXPORT st_table *st_init_table_with_size(struct st_hash_type *type, int size);
EXPORT st_table *st_init_numtable(void);
EXPORT st_table *st_init_numtable_with_size(int size);
EXPORT st_table *st_init_strtable(void);
EXPORT st_table *st_init_strtable_with_size(int size);
EXPORT void st_free_table(st_table *table);
EXPORT int st_lookup(st_table *table, const char *key, /*@out@*/ const void **value);
EXPORT int st_insert(st_table *table, const char *key, const void *value);
EXPORT void st_add_direct(st_table *table, const char *key, const void *value);
EXPORT st_table *st_copy(st_table *old_table);
EXPORT int st_delete(st_table *table, const void **key, /*@out@*/ const void **value);
EXPORT int st_delete_safe(st_table *table, const void **key,
		   /*@out@*/ const void **value, char *never);
EXPORT void st_foreach(st_table *table,
		enum st_retval (*func) (const char *key, void *record, void *arg),
		void *arg);
EXPORT void st_cleanup_safe(st_table *table, char *never);

#define ST_NUMCMP	((int (*)()) 0)
#define ST_NUMHASH	((int (*)()) -2)

#endif /* ST_INCLUDED */
