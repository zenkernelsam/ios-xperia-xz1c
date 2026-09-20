// _luaopen_debug @ 0x1004252ac
__int64 __fastcall luaopen_debug(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 16);
  luaL_setfuncs(a1, (__int64)&off_100731A68, 0);
  return 1;
}
