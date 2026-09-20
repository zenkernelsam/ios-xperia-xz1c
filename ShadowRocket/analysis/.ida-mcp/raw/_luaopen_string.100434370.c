// _luaopen_string @ 0x100434370
__int64 __fastcall luaopen_string(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 17);
  luaL_setfuncs(a1, (__int64)&off_1007322C8, 0);
  lua_createtable((__int64)a1, 0, 1);
  lua_pushstring((__int64)a1, "");
  lua_pushvalue((__int64)a1, 4294967294LL);
  lua_setmetatable((__int64)a1, 4294967294LL);
  lua_settop((__int64)a1, 0xFFFFFFFE);
  lua_pushvalue((__int64)a1, 4294967294LL);
  lua_setfield((__int64)a1, 4294967294LL, "__index");
  lua_settop((__int64)a1, 0xFFFFFFFE);
  return 1;
}
