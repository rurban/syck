/*
 * syck.c
 *
 * $Author$
 * $Date$
 *
 * Copyright (C) 2005 Zachary P. Landau <kapheine@divineinvasion.net>
 * slact touched this in 2008. blame him.
 */

#include <syck.h>
#include <string.h>
#include <stdlib.h>

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#ifndef lua_strlen
#define lua_strlen(a,b) lua_rawlen(a,b)
#endif

struct emitter_xtra {
	lua_State *L;
	luaL_Buffer output;
	st_data_t id;
};

struct parser_xtra {
	lua_State *L; //syck parser thread state
	lua_State *orig; //original API stack state
};

/*
static void stackDump (lua_State *L) {
      int i;
      int top = lua_gettop(L);
      for (i = 1; i <= top; i++) {  // repeat for each level 
        int t = lua_type(L, i);
		printf("%i:	", (top-i+1));
		switch (t) {
    
          case LUA_TSTRING:  // strings 
            printf("[string]");
            break;
    
          case LUA_TBOOLEAN:  // booleans 
            printf(lua_toboolean(L, i) ? "true" : "false");
            break;
    
          case LUA_TNUMBER:  // numbers 
            printf("%g", lua_tonumber(L, i));
            break;
    
          default:  // other values 
            printf("%s", lua_typename(L, t));
            break;
    
        }
        printf("\n");  // put a separator 
      }
      printf("\n----------\n");  // end the listing 
	  }
*/
SYMID
lua_syck_parser_handler(SyckParser *p, SyckNode *n)
{
	struct parser_xtra *bonus = (struct parser_xtra *)p->bonus;
	long o, o2, o3 = -1;
	SYMID oid;
	int i;

	if(!lua_checkstack(bonus->L, 1))
		luaL_error(bonus->orig,"syck parser wanted too much stack space.");
	
	switch (n->kind) {
		case syck_str_kind:
			if (n->type_id == NULL || strcmp(n->type_id, "str") == 0) {
				lua_pushlstring(bonus->L, n->data.str->ptr, n->data.str->len);
				o = lua_gettop(bonus->L);
			}
			else if (strcmp(n->type_id, "null") == 0)
			{
				lua_pushnil(bonus->L);
				o = lua_gettop(bonus->L);
			}
			else if (strcmp(n->type_id, "bool#yes") == 0)
			{
				lua_pushboolean(bonus->L, 1);
				o = lua_gettop(bonus->L);
			}
			else if (strcmp(n->type_id, "bool#no") == 0)
			{
				lua_pushboolean(bonus->L, 0);
				o = lua_gettop(bonus->L);
			}
			else if (strcmp(n->type_id, "float") == 0 || strcmp(n->type_id, "float#fix") == 0 || strcmp(n->type_id, "float#exp") == 0) 
			{
				double f;
				syck_str_blow_away_commas(n);
				f = strtod(n->data.str->ptr, NULL);
				lua_pushnumber(bonus->L, f);
				o = lua_gettop(bonus->L);
			}
			else if (strcmp(n->type_id, "int#hex") == 0)
			{
				long intVal = strtol(n->data.str->ptr, NULL, 16);
				lua_pushnumber(bonus->L, intVal);
				o = lua_gettop(bonus->L);
			}
			else if (strcmp(n->type_id, "int") == 0)
			{
				long intVal = strtol(n->data.str->ptr, NULL, 10);
				lua_pushnumber(bonus->L, intVal);
				o = lua_gettop(bonus->L);                 
			}
			else
			{
				lua_pushlstring(bonus->L, n->data.str->ptr, n->data.str->len);
				o = lua_gettop(bonus->L);
			}
			break;

		case syck_seq_kind:
			lua_newtable(bonus->L);
			o = lua_gettop(bonus->L);
			for ( i=0; i < n->data.list->idx; i++ )
			{
				oid = syck_seq_read(n, i);
				syck_lookup_sym(p, oid, (char **)&o2);
				lua_pushvalue(bonus->L, o2);
				lua_rawseti(bonus->L, o, i+1);
			}
			break;

		case syck_map_kind:
			lua_newtable(bonus->L);
			o = lua_gettop(bonus->L);
			for ( i=0; i < n->data.pairs->idx; i++ )
			{
				oid = syck_map_read(n, map_key, i);
				syck_lookup_sym(p, oid, (char **)&o2);
				oid = syck_map_read(n, map_value, i);
				syck_lookup_sym(p, oid, (char **)&o3);

				lua_pushvalue(bonus->L, o2);
				lua_pushvalue(bonus->L, o3);
				lua_settable(bonus->L, o);
			}
			break;
	}
	oid = syck_add_sym(p, (char *)o);
	return oid;
}

#define TAG_STR   "tag:yaml.org,2002:str"
#define TAG_INT   "tag:yaml.org,2002:int"
#define TAG_FLOAT "tag:yaml.org,2002:float"
#define TAG_BOOL  "tag:yaml.org,2002:bool"

/* order of map keys: by type, numbers and strings by value */
static int lua_syck_key_lt(lua_State *L)
{
	int t1 = lua_type(L, 1), t2 = lua_type(L, 2);
	if (t1 != t2)
		lua_pushboolean(L, t1 < t2);
	else if (t1 == LUA_TNUMBER || t1 == LUA_TSTRING)
		lua_pushboolean(L, lua_compare(L, 1, 2, LUA_OPLT));
	else
		lua_pushboolean(L, 0);
	return 1;
}

void lua_syck_emitter_handler(SyckEmitter *e, st_data_t data)
{
	struct emitter_xtra *bonus = (struct emitter_xtra *)e->bonus;
	int type = lua_type(bonus->L, -1);
	char buf[32];		/* find a better way, if possible */
	
	switch (type)
	{
		case LUA_TBOOLEAN:
			if (lua_toboolean(bonus->L, -1))
				strcpy(buf, "true");
			else
				strcpy(buf, "false");
			syck_emit_scalar(e, TAG_BOOL, scalar_none, 0, 0, 0, (char *)buf, strlen(buf));
			break;
		case LUA_TSTRING:
			syck_emit_scalar(e, TAG_STR, scalar_none, 0, 0, 0, (char *)lua_tostring(bonus->L, -1), lua_strlen(bonus->L, -1));
			break;
		case LUA_TNUMBER:
			; lua_Number lnum; //is it an int or a float?
			lnum = lua_tonumber(bonus->L, -1);
			int asInt = lnum;
			if(asInt == lnum) {
				snprintf(buf, sizeof(buf), "%i", asInt);
				syck_emit_scalar(e, TAG_INT, scalar_none, 0, 0, 0, buf, strlen(buf));
				break;
			}
			else
			{
				snprintf(buf, sizeof(buf), "%f", lnum);
				/* Remove trailing zeroes after the decimal point */
				int k;
				for (k = strlen(buf) - 1; buf[k] == '0' && buf[k - 1] != '.'; k--)
					buf[k] = '\0';
			}
			syck_emit_scalar(e, TAG_FLOAT, scalar_none, 0, 0, 0, buf, strlen(buf));
			break;
		case LUA_TTABLE:
		{
			lua_State *L = bonus->L;
			const int tbl = lua_gettop(L);
			const int len = (int)lua_rawlen(L, tbl);
			int i;
			luaL_checkstack(L, 8, "too deeply nested table");
			if (len > 0) { /* treat it as an array, in its order */
				syck_emit_seq(e, "table", seq_none);
				for (i = 1; i <= len; i++) {
					long idx = (long)bonus->id;
					lua_rawgeti(L, tbl, i);
					syck_emit_item(e, bonus->id);
					bonus->id = (st_data_t)(idx + 1);
					lua_pop(L, 1);
				}
				syck_emit_end(e);
			} else {	/* treat it as a map, with sorted keys */
				const int keys = tbl + 1;
				int n = 0;
				lua_newtable(L);
				lua_pushnil(L);
				while (lua_next(L, tbl) != 0) {
					lua_pop(L, 1);
					lua_pushvalue(L, -1);
					lua_rawseti(L, keys, ++n);
				}
				lua_getglobal(L, "table");
				if (lua_istable(L, -1)) {
					lua_getfield(L, -1, "sort");
					if (lua_isfunction(L, -1)) {
						lua_pushvalue(L, keys);
						lua_pushcfunction(L, lua_syck_key_lt);
						lua_call(L, 2, 0);
					} else {
						lua_pop(L, 1);
					}
				}
				lua_pop(L, 1);

				syck_emit_map(e, "table", map_none);
				for (i = 1; i <= n; i++) {
					long idx = (long)bonus->id;
					lua_rawgeti(L, keys, i);
					syck_emit_item(e, bonus->id);
					bonus->id = (st_data_t)(idx + 1);
					lua_rawget(L, tbl); /* the key to its value */
					idx = (long)bonus->id;
					syck_emit_item(e, bonus->id);
					bonus->id = (st_data_t)(idx + 1);
					lua_pop(L, 1);
				}
				syck_emit_end(e);
				lua_pop(L, 1); /* keys */
			}
			break;
		}
	}

	bonus->id++;
}

static void lua_syck_mark_emitter(SyckEmitter *e, st_data_t _idx)
{
	struct emitter_xtra *bonus = (struct emitter_xtra *)e->bonus;
	long idx = (long)_idx;
	int type = lua_type(bonus->L, idx);

	switch (type) {
		case LUA_TTABLE:
			lua_pushnil(bonus->L);  /* first key */
			while (lua_next(bonus->L, -2) != 0) {
				/* `key' is at index -2 and `value' at index -1 */
				syck_emitter_mark_node(e, bonus->id++);
				lua_syck_mark_emitter(e, (st_data_t)-1);
				lua_pop(bonus->L, 1);
			}
			break;
		default:
			syck_emitter_mark_node(e, bonus->id++);
			break;
	}
}

void lua_syck_output_handler(SyckEmitter *e, const char *str, long len)
{
	struct emitter_xtra *bonus = (struct emitter_xtra *)e->bonus;
	luaL_addlstring(&bonus->output, str, len);
}

void lua_syck_error_handler(SyckParser *p, const char *msg)
{
	//struct parser_xtra *bonus = (struct parser_xtra *)p->bonus;
	luaL_error(((struct parser_xtra *)p->bonus)->orig,
		   "Error at [Line %d, Col %d]: %s\n",
		   p->linect, p->cursor - p->lineptr, msg );
}

static int syck_load(lua_State *L)
{
	struct parser_xtra *bonus;
	SyckParser *parser;
	SYMID v;
	long obj = 0;
	int found;

	if (!luaL_checkstring(L, 1))
		luaL_typeerror(L, 1, "string");

	parser = syck_new_parser();
	/* the YAML 1.0 types, as yes and no */
	syck_parser_set_default_version(parser, 1, 0);
	parser->bonus = S_ALLOC_N(struct parser_xtra, 1);

	bonus = (struct parser_xtra *)parser->bonus;
	bonus->orig = L;
	bonus->L = lua_newthread(L);

	syck_parser_str(parser, (char *)lua_tostring(L, 1), lua_strlen(L, 1), NULL);
	syck_parser_handler(parser, lua_syck_parser_handler);
	syck_parser_error_handler(parser, lua_syck_error_handler);
	v = syck_parse(parser);
	/* the stack index of the root node in the thread, none if empty */
	found = syck_lookup_sym(parser, v, (char **)&obj);

	syck_free_parser(parser);

	if (found && obj > 0)
		lua_pushvalue(bonus->L, (int)obj);
	else
		lua_pushnil(bonus->L);
	lua_xmove(bonus->L, L, 1);
	lua_remove(L, -2); //remove the thread, we don't need it anymore.

	/* the parser is freed already */
	S_FREE( bonus );

	return 1;
}

static int syck_dump(lua_State *L)
{
	SyckEmitter *emitter;
	struct emitter_xtra *bonus;

	emitter = syck_new_emitter();
	syck_emitter_set_default_version(emitter, 1, 0);
	emitter->bonus = S_ALLOC_N(struct emitter_xtra, 1);


	bonus = (struct emitter_xtra *)emitter->bonus;
	/* create coro for the YAML output buffer */
	bonus->L = lua_newthread(L);
	luaL_buffinit(L, &bonus->output);

	syck_emitter_handler(emitter, lua_syck_emitter_handler);
	syck_output_handler(emitter, lua_syck_output_handler);

	/* the object to dump. luaL_buffinit may use the stack since Lua 5.4 */
	lua_pushvalue(L, 1);
	lua_xmove(L, bonus->L, 1);

	bonus->id = (st_data_t)1;
	lua_syck_mark_emitter(emitter, bonus->id);

	bonus->id = (st_data_t)1;
	syck_emit(emitter, bonus->id);
	syck_emitter_flush(emitter, 0);

	luaL_pushresult(&bonus->output);
	
	syck_free_emitter(emitter);
	
	if (bonus != NULL )
		S_FREE( bonus );

	return 1;
}

static const luaL_Reg sycklib[] = {
	{"load",	syck_load },
	{"dump",	syck_dump },
	{NULL, NULL}
};


static void set_info (lua_State *L)
{
	// Assumes the table is on top of the stack.
	lua_pushliteral (L, "_COPYRIGHT");
	lua_pushliteral (L, "Copyright (C) why the lucky stiff");
	lua_rawset(L, -3);
	//lua_settable (L, -3);
	lua_pushliteral (L, "_DESCRIPTION");
	lua_pushliteral (L, "YAML handling through the syck library");
	lua_rawset(L, -3);
	//lua_settable (L, -3);
	lua_pushliteral (L, "_VERSION");
	lua_pushliteral (L, "0.70");
	//lua_settable (L, -3);
	lua_rawset(L, -3);
}

LUALIB_API int luaopen_syck(lua_State *L)
{
#if LUA_VERSION_NUM < 502
	luaL_openlib(L, "syck", sycklib, 0);
	set_info(L);
#else
	luaL_newlib(L, sycklib);
	set_info(L);
	lua_setglobal(L, "syck");
#endif
	return 1;
}
