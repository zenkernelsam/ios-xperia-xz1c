// _luaopen_package @ 0x10042e3fc
__int64 __fastcall luaopen_package(_QWORD *a1)
{
  __int64 v2; // x20
  __int64 *v3; // x21
  __int64 v4; // t1

  lua_createtable((__int64)a1, 0, 0);
  v2 = 1;
  lua_createtable((__int64)a1, 0, 1);
  lua_pushcclosure((__int64)a1, (__int64)sub_10042E730, 0);
  lua_setfield((__int64)a1, 4294967294LL, "__gc");
  lua_setmetatable((__int64)a1, 4294967294LL);
  lua_rawsetp((__int64)a1, 4293966296LL, (__int64)&unk_100664700);
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 7);
  luaL_setfuncs(a1, (__int64)&off_1007320D8, 0);
  lua_createtable((__int64)a1, 4, 0);
  v3 = (__int64 *)off_100732178;
  do
  {
    lua_pushvalue((__int64)a1, 4294967294LL);
    v4 = *v3++;
    lua_pushcclosure((__int64)a1, v4, 1);
    lua_rawseti((__int64)a1, 4294967294LL, v2++);
  }
  while ( v2 != 5 );
  lua_setfield((__int64)a1, 4294967294LL, "searchers");
  sub_10042E638((int)a1, (int)"path", "LUA_PATH_5_3");
  sub_10042E638((int)a1, (int)"cpath", "LUA_CPATH_5_3");
  lua_pushstring((__int64)a1, "/\n;\n?\n!\n-\n");
  lua_setfield((__int64)a1, 4294967294LL, "config");
  luaL_getsubtable((__int64)a1, 4293966296LL, "_LOADED");
  lua_setfield((__int64)a1, 4294967294LL, "loaded");
  luaL_getsubtable((__int64)a1, 4293966296LL, "_PRELOAD");
  lua_setfield((__int64)a1, 4294967294LL, "preload");
  lua_rawgeti((__int64)a1, 4293966296LL, 2);
  lua_pushvalue((__int64)a1, 4294967294LL);
  luaL_setfuncs(a1, (__int64)&off_100732158, 1);
  lua_settop((__int64)a1, 0xFFFFFFFE);
  return 1;
}
