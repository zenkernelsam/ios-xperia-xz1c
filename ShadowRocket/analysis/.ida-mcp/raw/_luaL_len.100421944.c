// _luaL_len @ 0x100421944
__int64 __fastcall luaL_len(__int64 a1, __int64 a2)
{
  __int64 v3; // x20
  int v5; // [xsp+Ch] [xbp-14h] BYREF

  lua_len(a1, a2);
  v3 = lua_tointegerx(a1, 0xFFFFFFFFLL, &v5);
  if ( !v5 )
    luaL_error(a1, "object length is not an integer");
  lua_settop(a1, 0xFFFFFFFE);
  return v3;
}
