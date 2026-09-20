// _luaopen_os @ 0x10043000c
__int64 __fastcall luaopen_os(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 11);
  luaL_setfuncs(a1, (__int64)&off_1007321A0, 0);
  return 1;
}
