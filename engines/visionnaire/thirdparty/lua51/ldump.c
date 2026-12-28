/*
** save precompiled Lua chunks
** See Copyright Notice in lua.h
*/

/* the chunks are those of a 32-bit little endian machine (see lundump.c) */

#include <string.h>

#define ldump_c
#define LUA_CORE

#include "lua.h"

#include "lobject.h"
#include "lstate.h"
#include "lundump.h"

typedef struct {
 lua_State* L;
 lua_Writer writer;
 void* data;
 int strip;
 int status;
} DumpState;

static void DumpUnsigned(DumpState* D, uint64 x, int size)
{
 lu_byte b[8];
 int i;
 for (i=0; i<size; i++) b[i]=(lu_byte)((x>>(8*i))&0xFF);
 if (D->status==0)
 {
  lua_unlock(D->L);
  D->status=(*D->writer)(D->L,b,size,D->data);
  lua_lock(D->L);
 }
}

#define DumpChar(y,D)		DumpUnsigned(D,(lu_byte)(y),1)
#define DumpInt(x,D)		DumpUnsigned(D,(unsigned int)(x),4)

static void DumpNumber(lua_Number x, DumpState* D)
{
 double d=(double)x;
 uint64 bits;
 memcpy(&bits,&d,sizeof(bits));
 DumpUnsigned(D,bits,8);
}

static void DumpString(const TString* s, DumpState* D)
{
 if (s==NULL)
  DumpInt(0,D);
 else
 {
  size_t size=s->tsv.len+1;		/* include trailing '\0' */
  DumpInt(size,D);
  if (D->status==0)
  {
   lua_unlock(D->L);
   D->status=(*D->writer)(D->L,getstr(s),size,D->data);
   lua_lock(D->L);
  }
 }
}

static void DumpFunction(const Proto* f, const TString* p, DumpState* D);

static void DumpConstants(const Proto* f, DumpState* D)
{
 int i,n=f->sizek;
 DumpInt(n,D);
 for (i=0; i<n; i++)
 {
  const TValue* o=&f->k[i];
  DumpChar(ttype(o),D);
  switch (ttype(o))
  {
   case LUA_TBOOLEAN:
	DumpChar(bvalue(o),D);
	break;
   case LUA_TNUMBER:
	DumpNumber(nvalue(o),D);
	break;
   case LUA_TSTRING:
	DumpString(rawtsvalue(o),D);
	break;
   default:
	break;
  }
 }
 n=f->sizep;
 DumpInt(n,D);
 for (i=0; i<n; i++) DumpFunction(f->p[i],f->source,D);
}

static void DumpDebug(const Proto* f, DumpState* D)
{
 int i,n;
 n= (D->strip) ? 0 : f->sizelineinfo;
 DumpInt(n,D);
 for (i=0; i<n; i++) DumpInt(f->lineinfo[i],D);
 n= (D->strip) ? 0 : f->sizelocvars;
 DumpInt(n,D);
 for (i=0; i<n; i++)
 {
  DumpString(f->locvars[i].varname,D);
  DumpInt(f->locvars[i].startpc,D);
  DumpInt(f->locvars[i].endpc,D);
 }
 n= (D->strip) ? 0 : f->sizeupvalues;
 DumpInt(n,D);
 for (i=0; i<n; i++) DumpString(f->upvalues[i],D);
}

static void DumpFunction(const Proto* f, const TString* p, DumpState* D)
{
 int i;
 DumpString((f->source==p || D->strip) ? NULL : f->source,D);
 DumpInt(f->linedefined,D);
 DumpInt(f->lastlinedefined,D);
 DumpChar(f->nups,D);
 DumpChar(f->numparams,D);
 DumpChar(f->is_vararg,D);
 DumpChar(f->maxstacksize,D);
 DumpInt(f->sizecode,D);
 for (i=0; i<f->sizecode; i++) DumpInt(f->code[i],D);
 DumpConstants(f,D);
 DumpDebug(f,D);
}

static void DumpHeader(DumpState* D)
{
 static const lu_byte rest[]={LUAC_VERSION,LUAC_FORMAT,1,4,4,4,8,0};
 int i;
 for (i=0; i<4; i++) DumpChar(LUA_SIGNATURE[i],D);
 for (i=0; i<8; i++) DumpChar(rest[i],D);
}

/*
** dump Lua function as precompiled chunk
*/
int luaU_dump (lua_State* L, const Proto* f, lua_Writer w, void* data, int strip)
{
 DumpState D;
 D.L=L;
 D.writer=w;
 D.data=data;
 D.strip=strip;
 D.status=0;
 DumpHeader(&D);
 DumpFunction(f,NULL,&D);
 return D.status;
}
