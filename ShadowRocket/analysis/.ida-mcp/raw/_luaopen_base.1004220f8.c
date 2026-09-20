// _luaopen_base @ 0x1004220f8
__int64 __fastcall luaopen_base(_QWORD *a1)
{
  int i; // w20
  char *v3; // x0

  lua_rawgeti((__int64)a1, 4293966296LL, 2);
  luaL_setfuncs(a1, (__int64)&off_100731810, 0);
  lua_pushvalue((__int64)a1, 0xFFFFFFFFLL);
  lua_setfield((__int64)a1, 4294967294LL, "_G");
  lua_pushstring((__int64)a1, "Lua 5.3");
  lua_setfield((__int64)a1, 4294967294LL, "_VERSION");
  for ( i = 0; i != 9; ++i )
  {
    v3 = lua_typename((__int64)a1, i);
    lua_pushstring((__int64)a1, v3);
  }
  lua_pushcclosure((__int64)a1, (__int64)sub_1004221D0, 9);
  lua_setfield((__int64)a1, 4294967294LL, "type");
  return 1;
}
