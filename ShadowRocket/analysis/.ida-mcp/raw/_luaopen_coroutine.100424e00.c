// _luaopen_coroutine @ 0x100424e00
__int64 __fastcall luaopen_coroutine(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 7);
  luaL_setfuncs(a1, (__int64)&off_1007319E8, 0);
  return 1;
}
