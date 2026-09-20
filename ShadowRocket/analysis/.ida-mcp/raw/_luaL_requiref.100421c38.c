// _luaL_requiref @ 0x100421c38
__int64 __fastcall luaL_requiref(__int64 a1, char *a2, __int64 a3, int a4)
{
  __int64 result; // x0

  luaL_getsubtable(a1, 4293966296LL, "_LOADED");
  lua_getfield(a1, 0xFFFFFFFFLL, a2);
  if ( !(unsigned int)lua_toboolean(a1, 0xFFFFFFFFLL) )
  {
    lua_settop(a1, 0xFFFFFFFE);
    lua_pushcclosure(a1, a3, 0);
    lua_pushstring(a1, a2);
    lua_callk(a1, 1, 1, 0, 0);
    lua_pushvalue(a1, 0xFFFFFFFFLL);
    lua_setfield(a1, 4294967293LL, a2);
  }
  lua_rotate(a1, 4294967294LL, -1);
  result = lua_settop(a1, 0xFFFFFFFE);
  if ( a4 )
  {
    lua_pushvalue(a1, 0xFFFFFFFFLL);
    return lua_setglobal(a1, a2);
  }
  return result;
}
