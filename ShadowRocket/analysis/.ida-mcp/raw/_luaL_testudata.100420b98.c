// _luaL_testudata @ 0x100420b98
__int64 __fastcall luaL_testudata(__int64 a1, __int64 a2, char *a3)
{
  __int64 v6; // x20

  v6 = lua_touserdata(a1, a2);
  if ( v6 )
  {
    if ( (unsigned int)lua_getmetatable(a1, a2) )
    {
      lua_getfield(a1, 4293966296LL, a3);
      if ( !(unsigned int)lua_rawequal(a1, 0xFFFFFFFFLL, 4294967294LL) )
        v6 = 0;
      lua_settop(a1, 0xFFFFFFFD);
    }
    else
    {
      return 0;
    }
  }
  return v6;
}
