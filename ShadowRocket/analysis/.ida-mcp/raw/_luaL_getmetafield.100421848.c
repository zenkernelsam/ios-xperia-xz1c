// _luaL_getmetafield @ 0x100421848
__int64 __fastcall luaL_getmetafield(__int64 a1, __int64 a2, char *a3)
{
  __int64 v5; // x20
  unsigned int v6; // w21

  if ( !(unsigned int)lua_getmetatable(a1, a2) )
    return 0;
  lua_pushstring(a1, a3);
  v5 = lua_rawget(a1, 4294967294LL);
  if ( (_DWORD)v5 )
  {
    v6 = -2;
    lua_rotate(a1, 4294967294LL, -1);
  }
  else
  {
    v6 = -3;
  }
  lua_settop(a1, v6);
  return v5;
}
