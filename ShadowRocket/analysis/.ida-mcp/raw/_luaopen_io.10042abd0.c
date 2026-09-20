// _luaopen_io @ 0x10042abd0
__int64 __fastcall luaopen_io(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 11);
  luaL_setfuncs(a1, (__int64)&off_100731C50, 0);
  luaL_newmetatable((__int64)a1, "FILE*");
  lua_pushvalue((__int64)a1, 0xFFFFFFFFLL);
  lua_setfield((__int64)a1, 4294967294LL, "__index");
  luaL_setfuncs(a1, (__int64)&off_100731D10, 0);
  lua_settop((__int64)a1, 0xFFFFFFFE);
  sub_10042ACDC(a1, __stdinp, "_IO_input", "stdin");
  sub_10042ACDC(a1, __stdoutp, "_IO_output", "stdout");
  sub_10042ACDC(a1, __stderrp, 0, "stderr");
  return 1;
}
