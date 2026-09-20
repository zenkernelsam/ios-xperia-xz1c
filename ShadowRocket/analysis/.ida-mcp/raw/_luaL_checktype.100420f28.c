// _luaL_checktype @ 0x100420f28
__int64 __fastcall luaL_checktype(__int64 a1, __int64 a2, int a3)
{
  __int64 result; // x0
  char *v7; // x2

  result = lua_type(a1, a2);
  if ( (_DWORD)result != a3 )
  {
    v7 = lua_typename(a1, a3);
    return sub_100420C70(a1, a2, v7);
  }
  return result;
}
