// _luaL_optinteger @ 0x100421114
__int64 __fastcall luaL_optinteger(__int64 a1, __int64 a2, __int64 a3)
{
  if ( (int)lua_type(a1, a2) < 1 )
    return a3;
  else
    return luaL_checkinteger(a1, a2);
}
