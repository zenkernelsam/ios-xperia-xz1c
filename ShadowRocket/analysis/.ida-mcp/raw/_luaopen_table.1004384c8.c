// _luaopen_table @ 0x1004384c8
__int64 __fastcall luaopen_table(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 7);
  luaL_setfuncs(a1, (__int64)&off_1007323E8, 0);
  return 1;
}
