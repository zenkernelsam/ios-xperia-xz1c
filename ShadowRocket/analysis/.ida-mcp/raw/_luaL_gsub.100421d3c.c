// _luaL_gsub @ 0x100421d3c
__int64 __fastcall luaL_gsub(__int64 a1, char *a2, char *__s, char *a4)
{
  size_t v8; // x23
  char *v9; // x0
  char *v10; // x24
  char *v11; // x0
  __int64 *v13; // [xsp+8h] [xbp-2068h] BYREF
  __int128 v14; // [xsp+10h] [xbp-2060h]
  __int64 v15; // [xsp+20h] [xbp-2050h]
  __int64 v16; // [xsp+28h] [xbp-2048h] BYREF

  v8 = strlen(__s);
  v15 = a1;
  v13 = &v16;
  v14 = xmmword_100664510;
  v9 = strstr(a2, __s);
  if ( v9 )
  {
    v10 = v9;
    do
    {
      v11 = luaL_prepbuffsize((const void **)&v13, v10 - a2);
      memcpy(v11, a2, v10 - a2);
      *((_QWORD *)&v14 + 1) += v10 - a2;
      luaL_addstring((__int64)&v13, a4);
      a2 = &v10[v8];
      v10 = strstr(&v10[v8], __s);
    }
    while ( v10 );
  }
  luaL_addstring((__int64)&v13, a2);
  luaL_pushresult((__int64)&v13);
  return lua_tolstring(a1, 0xFFFFFFFFLL, 0);
}
