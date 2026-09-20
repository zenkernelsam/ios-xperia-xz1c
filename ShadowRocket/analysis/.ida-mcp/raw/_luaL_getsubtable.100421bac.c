// _luaL_getsubtable @ 0x100421bac
__int64 __fastcall luaL_getsubtable(__int64 a1, __int64 a2, char *a3)
{
  __int64 v7; // x21

  if ( (unsigned int)lua_getfield(a1, a2, a3) == 5 )
    return 1;
  lua_settop(a1, 0xFFFFFFFE);
  v7 = lua_absindex(a1, a2);
  lua_createtable(a1, 0, 0);
  lua_pushvalue(a1, 0xFFFFFFFFLL);
  lua_setfield(a1, v7, a3);
  return 0;
}
