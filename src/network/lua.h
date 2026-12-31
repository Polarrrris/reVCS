// The part of Lua 5.0.2 that the scripts of the network game use (the names are those of Lua, https://www.lua.org).
// The original contains the whole library, made for `float` instead of `double`
#pragma once
#include "types.h"
extern "C" {
struct lua_State;
typedef float lua_Number;
typedef int32 (*lua_CFunction)(lua_State *L);
struct luaL_reg {
	const char *name;
	lua_CFunction func;
};
enum {
	LUA_TNONE = -1,
	LUA_TNIL,
	LUA_TBOOLEAN,
	LUA_TLIGHTUSERDATA,
	LUA_TNUMBER,
	LUA_TSTRING,
	LUA_TTABLE,
	LUA_TFUNCTION,
	LUA_TUSERDATA,
	LUA_TTHREAD,
};
#define LUA_REGISTRYINDEX (-10000)
#define LUA_GLOBALSINDEX (-10001)
#define lua_upvalueindex(i) (LUA_GLOBALSINDEX - (i))
int32 lua_gettop(lua_State *L);
void lua_settop(lua_State *L, int32 idx);
void lua_pushvalue(lua_State *L, int32 idx);
void lua_remove(lua_State *L, int32 idx);
void lua_replace(lua_State *L, int32 idx);
void lua_insert(lua_State *L, int32 idx);
int32 lua_type(lua_State *L, int32 idx);
int32 lua_isnumber(lua_State *L, int32 idx);
int32 lua_isstring(lua_State *L, int32 idx);
int32 lua_isuserdata(lua_State *L, int32 idx);
lua_Number lua_tonumber(lua_State *L, int32 idx);
int32 lua_toboolean(lua_State *L, int32 idx);
const char *lua_tostring(lua_State *L, int32 idx);
void *lua_touserdata(lua_State *L, int32 idx);
void lua_pushnil(lua_State *L);
void lua_pushnumber(lua_State *L, lua_Number n);
void lua_pushlstring(lua_State *L, const char *s, size_t l);
void lua_pushstring(lua_State *L, const char *s);
void lua_pushcclosure(lua_State *L, lua_CFunction fn, int32 n);
void lua_pushboolean(lua_State *L, int32 b);
void lua_pushlightuserdata(lua_State *L, void *p);
void lua_gettable(lua_State *L, int32 idx);
void lua_rawget(lua_State *L, int32 idx);
void lua_rawgeti(lua_State *L, int32 idx, int32 n);
void lua_newtable(lua_State *L);
void *lua_newuserdata(lua_State *L, size_t size);
void lua_settable(lua_State *L, int32 idx);
void lua_rawset(lua_State *L, int32 idx);
void lua_rawseti(lua_State *L, int32 idx, int32 n);
int32 lua_setmetatable(lua_State *L, int32 idx);
void lua_call(lua_State *L, int32 nargs, int32 nresults);
int32 lua_yield(lua_State *L, int32 nresults);
int32 lua_pcall(lua_State *L, int32 nargs, int32 nresults, int32 errfunc);
int32 lua_next(lua_State *L, int32 idx);
int32 lua_dostring(lua_State *L, const char *s);
int32 luaL_typerror(lua_State *L, int32 narg, const char *tname);
int32 luaL_argerror(lua_State *L, int32 narg, const char *extramsg);
const char *luaL_checklstring(lua_State *L, int32 narg, size_t *l);
lua_Number luaL_checknumber(lua_State *L, int32 narg);
lua_Number luaL_optnumber(lua_State *L, int32 narg, lua_Number def);
int32 luaL_newmetatable(lua_State *L, const char *tname);
void luaL_getmetatable(lua_State *L, const char *tname);
void *luaL_checkudata(lua_State *L, int32 ud, const char *tname);
int32 luaL_error(lua_State *L, const char *fmt, ...);
int32 luaL_ref(lua_State *L, int32 t);
void luaL_unref(lua_State *L, int32 t, int32 ref);
}
#define lua_pop(L, n) lua_settop(L, -(n) - 1)
#define lua_istable(L, n) (lua_type(L, n) == LUA_TTABLE)
#define lua_isboolean(L, n) (lua_type(L, n) == LUA_TBOOLEAN)
#define lua_islightuserdata(L, n) (lua_type(L, n) == LUA_TLIGHTUSERDATA)
#define lua_isfunction(L, n) (lua_type(L, n) == LUA_TFUNCTION)
#define lua_isnil(L, n) (lua_type(L, n) == LUA_TNIL)
#define lua_isnoneornil(L, n) (lua_type(L, n) <= 0)
#define lua_pushliteral(L, s) lua_pushlstring(L, "" s, sizeof(s) - 1)
#define lua_getglobal(L, s) (lua_pushstring(L, s), lua_gettable(L, LUA_GLOBALSINDEX))
#define luaL_checkstring(L, n) luaL_checklstring(L, n, nil)
