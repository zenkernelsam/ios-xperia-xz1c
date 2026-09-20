// _luaL_checkinteger @ 0x100421088
__int64 __fastcall luaL_checkinteger(__int64 a1, __int64 a2)
{
  __int64 v4; // x20
  char *v5; // x0
  int v7; // [xsp+Ch] [xbp-24h] BYREF

  v4 = lua_tointegerx(a1, a2, &v7);
  if ( !v7 )
  {
    if ( (unsigned int)lua_isnumber(a1, a2) )
    {
      luaL_argerror(a1, a2);
    }
    else
    {
      v5 = lua_typename(a1, 3);
      sub_100420C70(a1, a2, v5);
    }
  }
  return v4;
}
