// _luaopen_math @ 0x10042d8ec
__int64 __fastcall luaopen_math(_QWORD *a1)
{
  luaL_checkversion_((__int64)a1, 136, 503.0);
  lua_createtable((__int64)a1, 0, 27);
  luaL_setfuncs(a1, (__int64)&off_100731F18, 0);
  lua_pushnumber((__int64)a1, 3.14159265);
  lua_setfield((__int64)a1, 4294967294LL, "pi");
  lua_pushnumber((__int64)a1, INFINITY);
  lua_setfield((__int64)a1, 4294967294LL, "huge");
  lua_pushinteger((__int64)a1, 0x7FFFFFFFFFFFFFFFLL);
  lua_setfield((__int64)a1, 4294967294LL, "maxinteger");
  lua_pushinteger((__int64)a1, 0x8000000000000000LL);
  lua_setfield((__int64)a1, 4294967294LL, "mininteger");
  return 1;
}
