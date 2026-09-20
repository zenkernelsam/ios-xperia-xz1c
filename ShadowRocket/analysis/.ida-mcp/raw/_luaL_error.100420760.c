// _luaL_error @ 0x100420760
__int64 __fastcall luaL_error(__int64 a1, char *a2)
{
  luaL_where(a1, 1);
  lua_pushvfstring(a1, a2);
  lua_concat(a1, 2);
  return lua_error();
}
