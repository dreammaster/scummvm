/*
** The library functions that LuaJIT 2.1 (built with LUAJIT_ENABLE_LUA52COMPAT)
** adds to those of Lua 5.1, and its random numbers.
** Not part of the Lua distribution; under the same terms.
*/

#include <math.h>
#include <string.h>

#define ljit_c
#define LUA_LIB

#include "lua.h"

#include "lauxlib.h"
#include "lfunc.h"
#include "lobject.h"
#include "lstate.h"
#include "lualib.h"


/*
** {======================================================
** Random numbers: the Tausworthe generator with a period of 2^223, so that
** a seed gives the same numbers as in the original
** =======================================================
*/

typedef struct RandomState {
  uint64 gen[4];
} RandomState;


static double random_step (RandomState *rs) {
  static const int shifts[4][3] = {
    {63, 31, 18}, {58, 19, 28}, {55, 24, 7}, {47, 21, 8}
  };
  uint64 r = 0;
  double d;
  int i;
  for (i = 0; i < 4; i++) {
    int k = shifts[i][0], q = shifts[i][1], s = shifts[i][2];
    uint64 z = rs->gen[i];
    z = (((z << q) ^ z) >> (k - s)) ^ ((z & (~(uint64)0 << (64 - k))) << s);
    r ^= z;
    rs->gen[i] = z;
  }
  r = (r & (((uint64)1 << 52) - 1)) | ((uint64)0x3FF << 52);
  memcpy(&d, &r, sizeof(d));
  return d - 1.0;
}


static void random_init (RandomState *rs, double d) {
  unsigned int r = 0x11090601;  /* 64 minus each k */
  int i;
  for (i = 0; i < 4; i++) {
    uint64 u;
    unsigned int m = 1u << (r & 255);
    r >>= 8;
    d = d * 3.14159265358979323846 + 2.7182818284590452354;
    memcpy(&u, &d, sizeof(u));
    if (u < m) u += m;
    rs->gen[i] = u;
  }
  for (i = 0; i < 10; i++)
    random_step(rs);
}


static int math_random (lua_State *L) {
  RandomState *rs = (RandomState *)lua_touserdata(L, lua_upvalueindex(1));
  double d = random_step(rs);
  int n = lua_gettop(L);
  if (n == 1)
    d = floor(d * luaL_checknumber(L, 1)) + 1.0;
  else if (n > 1) {
    double low = luaL_checknumber(L, 1);
    d = floor(d * (luaL_checknumber(L, 2) - low + 1.0)) + low;
  }
  lua_pushnumber(L, d);
  return 1;
}


static int math_randomseed (lua_State *L) {
  random_init((RandomState *)lua_touserdata(L, lua_upvalueindex(1)),
              luaL_checknumber(L, 1));
  return 0;
}

/* }====================================================== */


/*
** {======================================================
** Basic functions
** =======================================================
*/

static const char *generic_reader52 (lua_State *L, void *ud, size_t *size) {
  int *first = (int *)ud;
  const char *mode = lua_tostring(L, 3);
  const char *s;
  luaL_checkstack(L, 2, "too many nested functions");
  lua_pushvalue(L, 1);  /* get function */
  lua_call(L, 0, 1);  /* call it */
  if (lua_isnil(L, -1)) {
    lua_pop(L, 1);
    *size = 0;
    return NULL;
  }
  if (!lua_isstring(L, -1))
    luaL_error(L, "reader function must return a string");
  lua_replace(L, 5);  /* save string in a reserved stack slot */
  s = lua_tolstring(L, 5, size);
  if (*first && *size > 0) {
    *first = 0;
    if (mode && !strchr(mode, *s == LUA_SIGNATURE[0] ? 'b' : 't'))
      luaL_error(L, "attempt to load chunk with wrong mode");
  }
  return s;
}


/* load(chunk [, name [, mode [, env]]]), where the chunk is text or a function */
static int base_load (lua_State *L) {
  int hasenv = lua_gettop(L) >= 4;
  int status;
  luaL_optstring(L, 3, NULL);
  if (lua_isstring(L, 1)) {
    size_t l;
    const char *s = lua_tolstring(L, 1, &l);
    const char *name = luaL_optstring(L, 2, s);
    const char *mode = lua_tostring(L, 3);
    lua_settop(L, 4);
    if (mode && !strchr(mode, *s == LUA_SIGNATURE[0] ? 'b' : 't')) {
      lua_pushliteral(L, "attempt to load chunk with wrong mode");
      status = LUA_ERRSYNTAX;
    }
    else
      status = luaL_loadbuffer(L, s, l, name);
  }
  else {
    const char *name = luaL_optstring(L, 2, "=(load)");
    int first = 1;
    luaL_checktype(L, 1, LUA_TFUNCTION);
    lua_settop(L, 5);  /* the last is a reserved slot */
    status = lua_load(L, generic_reader52, &first, name);
  }
  if (status != 0) {
    lua_pushnil(L);
    lua_insert(L, -2);  /* put before error message */
    return 2;
  }
  if (hasenv) {
    lua_pushvalue(L, 4);
    lua_setfenv(L, -2);
  }
  return 1;
}


static int base_rawlen (lua_State *L) {
  luaL_argcheck(L, lua_istable(L, 1) || lua_type(L, 1) == LUA_TSTRING, 1,
                "table or string expected");
  lua_pushinteger(L, lua_objlen(L, 1));
  return 1;
}


static int co_running (lua_State *L) {
  lua_pushboolean(L, lua_pushthread(L));
  return 2;
}


static int co_isyieldable (lua_State *L) {
  lua_pushboolean(L, lua_isyieldable(L));
  return 1;
}

/* }====================================================== */


/*
** {======================================================
** Tables
** =======================================================
*/

static int tab_pack (lua_State *L) {
  int n = lua_gettop(L);
  int i;
  lua_createtable(L, n, 1);
  lua_insert(L, 1);
  for (i = n; i > 0; i--)
    lua_rawseti(L, 1, i);
  lua_pushinteger(L, n);
  lua_setfield(L, 1, "n");
  return 1;
}


static int tab_move (lua_State *L) {
  int f = luaL_checkint(L, 2);
  int e = luaL_checkint(L, 3);
  int t = luaL_checkint(L, 4);
  int tt = lua_isnoneornil(L, 5) ? 1 : 5;
  luaL_checktype(L, 1, LUA_TTABLE);
  luaL_checktype(L, tt, LUA_TTABLE);
  if (e >= f) {
    int d = t - f;
    int up = t > e || t <= f || (tt != 1 && !lua_rawequal(L, 1, tt));
    int i;
    for (i = 0; i <= e - f; i++) {
      int from = up ? f + i : e - i;
      lua_pushinteger(L, from + d);
      lua_pushinteger(L, from);
      lua_gettable(L, 1);
      lua_settable(L, tt);
    }
  }
  lua_pushvalue(L, tt);
  return 1;
}


static int tab_new (lua_State *L) {
  lua_createtable(L, luaL_checkint(L, 1), luaL_checkint(L, 2));
  return 1;
}


static int tab_clear (lua_State *L) {
  luaL_checktype(L, 1, LUA_TTABLE);
  lua_settop(L, 1);
  lua_pushnil(L);
  while (lua_next(L, 1)) {
    lua_pop(L, 1);
    lua_pushvalue(L, 2);
    lua_pushnil(L);
    lua_rawset(L, 1);
  }
  return 0;
}


static int open_tabnew (lua_State *L) {
  lua_pushcfunction(L, tab_new);
  return 1;
}


static int open_tabclear (lua_State *L) {
  lua_pushcfunction(L, tab_clear);
  return 1;
}

/* }====================================================== */


/*
** {======================================================
** Debug information
** =======================================================
*/

static UpVal **checkupvalue (lua_State *L, int f, int n) {
  Closure *c;
  int i = luaL_checkint(L, n);
  luaL_checktype(L, f, LUA_TFUNCTION);
  luaL_argcheck(L, !lua_iscfunction(L, f), f, "Lua function expected");
  c = (Closure *)lua_topointer(L, f);
  luaL_argcheck(L, 1 <= i && i <= c->l.nupvalues, n, "invalid upvalue index");
  return &c->l.upvals[i - 1];
}


static int debug_upvalueid (lua_State *L) {
  lua_pushlightuserdata(L, *checkupvalue(L, 1, 2));
  return 1;
}


static int debug_upvaluejoin (lua_State *L) {
  UpVal **to = checkupvalue(L, 1, 2);
  UpVal **from = checkupvalue(L, 3, 4);
  *to = *from;
  luaC_objbarrier(L, (Closure *)lua_topointer(L, 1), *from);
  return 0;
}


static int debug_getuservalue (lua_State *L) {
  if (lua_type(L, 1) == LUA_TUSERDATA)
    lua_getfenv(L, 1);
  else
    lua_pushnil(L);
  return 1;
}


static int debug_setuservalue (lua_State *L) {
  luaL_checktype(L, 1, LUA_TUSERDATA);
  luaL_checktype(L, 2, LUA_TTABLE);
  lua_settop(L, 2);
  lua_setfenv(L, 1);
  return 1;
}

/* }====================================================== */


/*
** {======================================================
** Operations on bits
** =======================================================
*/

typedef unsigned int Bits;


static Bits checkbits (lua_State *L, int arg) {
  lua_Number n = luaL_checknumber(L, arg) + 6755399441055744.0;  /* 2^52 + 2^51 */
  uint64 u;
  memcpy(&u, &n, sizeof(u));
  return (Bits)(u & 0xFFFFFFFF);
}


static int pushbits (lua_State *L, Bits b) {
  lua_pushnumber(L, (lua_Number)(int)b);
  return 1;
}


static int bit_tobit (lua_State *L) { return pushbits(L, checkbits(L, 1)); }
static int bit_bnot (lua_State *L) { return pushbits(L, ~checkbits(L, 1)); }


static int bit_band (lua_State *L) {
  Bits b = checkbits(L, 1);
  int i;
  for (i = lua_gettop(L); i > 1; i--) b &= checkbits(L, i);
  return pushbits(L, b);
}


static int bit_bor (lua_State *L) {
  Bits b = checkbits(L, 1);
  int i;
  for (i = lua_gettop(L); i > 1; i--) b |= checkbits(L, i);
  return pushbits(L, b);
}


static int bit_bxor (lua_State *L) {
  Bits b = checkbits(L, 1);
  int i;
  for (i = lua_gettop(L); i > 1; i--) b ^= checkbits(L, i);
  return pushbits(L, b);
}


static int bit_lshift (lua_State *L) {
  Bits b = checkbits(L, 1);
  return pushbits(L, b << (checkbits(L, 2) & 31));
}


static int bit_rshift (lua_State *L) {
  Bits b = checkbits(L, 1);
  return pushbits(L, b >> (checkbits(L, 2) & 31));
}


static int bit_arshift (lua_State *L) {
  Bits b = checkbits(L, 1);
  Bits n = checkbits(L, 2) & 31;
  return pushbits(L, (b >> n) | ((b >> 31) && n ? ~(Bits)0 << (32 - n) : 0));
}


static Bits rotate (Bits b, Bits n) {
  n &= 31;
  return n ? (b << n) | (b >> (32 - n)) : b;
}


static int bit_rol (lua_State *L) {
  Bits b = checkbits(L, 1);
  return pushbits(L, rotate(b, checkbits(L, 2)));
}


static int bit_ror (lua_State *L) {
  Bits b = checkbits(L, 1);
  return pushbits(L, rotate(b, 0u - checkbits(L, 2)));
}


static int bit_bswap (lua_State *L) {
  Bits b = checkbits(L, 1);
  return pushbits(L, (b >> 24) | ((b >> 8) & 0xFF00) | ((b & 0xFF00) << 8) | (b << 24));
}


static int bit_tohex (lua_State *L) {
  Bits b = checkbits(L, 1);
  int n = lua_isnone(L, 2) ? 8 : (int)checkbits(L, 2);
  const char *digits = "0123456789abcdef";
  char buff[8];
  int i;
  if (n < 0) {
    n = -n;
    digits = "0123456789ABCDEF";
  }
  if (n > 8 || n < 0) n = 8;
  for (i = n - 1; i >= 0; i--) {
    buff[i] = digits[b & 15];
    b >>= 4;
  }
  lua_pushlstring(L, buff, n);
  return 1;
}

/* }====================================================== */


/* there is no compiler to switch, so the functions of `jit' do nothing */
static int jit_none (lua_State *L) {
  (void)L;
  return 0;
}


static int jit_status (lua_State *L) {
  lua_pushboolean(L, 0);
  return 1;
}


static const luaL_Reg debugfuncs[] = {
  {"getuservalue", debug_getuservalue},
  {"setuservalue", debug_setuservalue},
  {"upvalueid", debug_upvalueid},
  {"upvaluejoin", debug_upvaluejoin},
  {NULL, NULL}
};


static const luaL_Reg bitlib[] = {
  {"arshift", bit_arshift},
  {"band", bit_band},
  {"bnot", bit_bnot},
  {"bor", bit_bor},
  {"bswap", bit_bswap},
  {"bxor", bit_bxor},
  {"lshift", bit_lshift},
  {"rol", bit_rol},
  {"ror", bit_ror},
  {"rshift", bit_rshift},
  {"tobit", bit_tobit},
  {"tohex", bit_tohex},
  {NULL, NULL}
};


static const luaL_Reg jitlib[] = {
  {"attach", jit_none},
  {"flush", jit_none},
  {"off", jit_none},
  {"on", jit_none},
  {"status", jit_status},
  {NULL, NULL}
};


LUALIB_API int luaopen_jit (lua_State *L) {
  RandomState *rs;

  lua_getglobal(L, LUA_MATHLIBNAME);
  rs = (RandomState *)lua_newuserdata(L, sizeof(RandomState));
  random_init(rs, 0.0);
  lua_pushvalue(L, -1);
  lua_pushcclosure(L, math_random, 1);
  lua_setfield(L, -3, "random");
  lua_pushcclosure(L, math_randomseed, 1);
  lua_setfield(L, -2, "randomseed");
  lua_pop(L, 1);
  if (!lua_isjit(L)) return 0;

  lua_pushcfunction(L, base_load);
  lua_pushvalue(L, -1);
  lua_setglobal(L, "load");
  lua_setglobal(L, "loadstring");
  lua_pushcfunction(L, base_rawlen);
  lua_setglobal(L, "rawlen");

  lua_getglobal(L, LUA_COLIBNAME);
  lua_pushcfunction(L, co_running);
  lua_setfield(L, -2, "running");
  lua_pushcfunction(L, co_isyieldable);
  lua_setfield(L, -2, "isyieldable");

  lua_getglobal(L, LUA_TABLIBNAME);
  lua_pushcfunction(L, tab_pack);
  lua_setfield(L, -2, "pack");
  lua_pushcfunction(L, tab_move);
  lua_setfield(L, -2, "move");
  lua_getglobal(L, "unpack");
  lua_setfield(L, -2, "unpack");

  /* modules that a script has to ask for */
  luaL_findtable(L, LUA_REGISTRYINDEX, "_PRELOAD", 2);
  lua_pushcfunction(L, open_tabnew);
  lua_setfield(L, -2, "table.new");
  lua_pushcfunction(L, open_tabclear);
  lua_setfield(L, -2, "table.clear");

  lua_getglobal(L, LUA_DBLIBNAME);
  luaL_openlib(L, NULL, debugfuncs, 0);
  luaL_register(L, "bit", bitlib);

  luaL_register(L, "jit", jitlib);
  lua_pushliteral(L, "Windows");
  lua_setfield(L, -2, "os");
  lua_pushliteral(L, "x86");
  lua_setfield(L, -2, "arch");
  lua_pushliteral(L, "LuaJIT 2.1.0-beta3");
  lua_setfield(L, -2, "version");
  lua_pushinteger(L, 20100);
  lua_setfield(L, -2, "version_num");
  return 0;
}


static const luaL_Reg libs[] = {
  {"", luaopen_base},
  {LUA_TABLIBNAME, luaopen_table},
  {LUA_STRLIBNAME, luaopen_string},
  {LUA_MATHLIBNAME, luaopen_math},
  {LUA_DBLIBNAME, luaopen_debug},
  {"", luaopen_jit},
  {NULL, NULL}
};


LUALIB_API void luaL_openlibs (lua_State *L) {
  const luaL_Reg *lib;
  for (lib = libs; lib->func; lib++) {
    lua_pushcfunction(L, lib->func);
    lua_pushstring(L, lib->name);
    lua_call(L, 1, 0);
  }
}
