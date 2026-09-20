// _luaL_callmeta @ 0x1004218cc
__int64 __fastcall luaL_callmeta(__int64 a1, __int64 a2, char *a3)
{
  __int64 v5; // x20
  __int64 v6; // x20

  v5 = lua_absindex(a1, a2);
  if ( !(unsigned int)luaL_getmetafield(a1, v5, a3) )
    return 0;
  lua_pushvalue(a1, v5);
  v6 = 1;
  lua_callk(a1, 1, 1, 0, 0);
  return v6;
}
