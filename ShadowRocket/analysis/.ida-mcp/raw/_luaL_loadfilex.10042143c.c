// _luaL_loadfilex @ 0x10042143c
__int64 __fastcall luaL_loadfilex(__int64 a1, const char *a2, __int64 a3)
{
  int v6; // w20
  const char *v7; // x1
  char *v8; // x9
  int v9; // w8
  char *v10; // x10
  const char *v11; // x0
  __int64 v12; // x22
  FILE *v13; // x23
  int v14; // w24
  int v16; // [xsp+14h] [xbp-45Ch] BYREF
  _DWORD v17[2]; // [xsp+18h] [xbp-458h] BYREF
  FILE *v18; // [xsp+20h] [xbp-450h]

  v6 = lua_gettop(a1);
  if ( a2 )
  {
    lua_pushfstring(a1, "@%s");
    v18 = fopen(a2, "r");
    if ( !v18 )
    {
      v7 = "open";
LABEL_19:
      sub_10042163C(a1, v7, (unsigned int)(v6 + 1));
      return 7;
    }
  }
  else
  {
    lua_pushstring(a1, "=stdin");
    v18 = __stdinp;
  }
  if ( (unsigned int)sub_1004216C4(v17, &v16) )
  {
    v8 = (char *)v17 + v17[0]++;
    v8[16] = 10;
  }
  v9 = v16;
  if ( a2 && v16 == 27 )
  {
    v18 = freopen(a2, "rb", v18);
    if ( !v18 )
    {
      v7 = "reopen";
      goto LABEL_19;
    }
    sub_1004216C4(v17, &v16);
    v9 = v16;
  }
  if ( v9 != -1 )
  {
    v10 = (char *)v17 + v17[0]++;
    v10[16] = v9;
  }
  v11 = (const char *)lua_tolstring(a1, 0xFFFFFFFFLL, 0);
  v12 = lua_load(a1, (__int64)sub_100421794, (__int64)v17, v11, a3);
  v13 = v18;
  v14 = ferror(v18);
  if ( a2 )
    fclose(v13);
  if ( v14 )
  {
    lua_settop(a1, v6 + 1);
    v7 = "read";
    goto LABEL_19;
  }
  lua_rotate(a1, (unsigned int)(v6 + 1), -1);
  lua_settop(a1, 0xFFFFFFFE);
  return v12;
}
