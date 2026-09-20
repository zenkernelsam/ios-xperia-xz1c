// _luaopen_utf8 @ 0x100439ffc
__int64 __fastcall luaopen_utf8(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 6);
  luaL_setfuncs(a1, (__int64)&off_100732580, 0);
  lua_pushlstring((__int64)a1, &unk_100664928, 0xEu);
  lua_setfield((__int64)a1, 4294967294LL, "charpattern");
  return 1;
}
