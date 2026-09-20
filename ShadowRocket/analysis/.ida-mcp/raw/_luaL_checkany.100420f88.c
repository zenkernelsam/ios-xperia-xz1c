// _luaL_checkany @ 0x100420f88
__int64 __fastcall luaL_checkany(__int64 a1, __int64 a2)
{
  int v2; // w19
  __int64 result; // x0

  v2 = a2;
  result = lua_type(a1, a2);
  if ( (_DWORD)result == -1 )
    return luaL_argerror(a1, v2);
  return result;
}
