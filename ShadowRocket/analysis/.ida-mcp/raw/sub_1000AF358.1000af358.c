// sub_1000AF358 @ 0x1000af358
_BYTE *__fastcall sub_1000AF358(__int64 a1, __int64 a2, char *a3, __int64 a4)
{
  _BYTE *v8; // x19
  _QWORD *v9; // x21
  __int64 v10; // x23

  v8 = calloc(1u, 0x78u);
  v8[112] = sub_1000EAC88(a3);
  *((_QWORD *)v8 + 13) = 0x100000006LL;
  v9 = calloc(1u, 0x10u);
  v10 = luaL_newstate();
  *v9 = v10;
  luaL_openlibs();
  luaL_requiref(v10, "http", sub_10005BD48, 1);
  luaL_requiref(v10, "crypto", sub_1000D2300, 1);
  luaL_requiref(v10, "network", sub_10014D540, 1);
  luaL_requiref(v10, "backend", sub_100151084, 1);
  lua_createtable(v10, 0, 0);
  lua_pushstring(v10, "user");
  lua_pushstring(v10, a1);
  lua_settable(v10, 4294967293LL);
  lua_pushstring(v10, "password");
  lua_pushstring(v10, a2);
  lua_settable(v10, 4294967293LL);
  lua_pushstring(v10, "method");
  lua_pushstring(v10, a3);
  lua_settable(v10, 4294967293LL);
  lua_setglobal(v10, "settings");
  if ( a4 && !(unsigned int)luaL_loadfilex(v10, a4, 0) )
    lua_pcallk(v10, 0, 0xFFFFFFFFLL, 0, 0, 0);
  *(_QWORD *)v8 = v9;
  return v8;
}
