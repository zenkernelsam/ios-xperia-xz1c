// _luaL_checkstack @ 0x100420ec0
__int64 __fastcall luaL_checkstack(_QWORD *a1, int a2, __int64 a3)
{
  __int64 result; // x0

  result = lua_checkstack(a1, a2 + 20);
  if ( !(_DWORD)result )
  {
    if ( a3 )
      return luaL_error((__int64)a1, "stack overflow (%s)");
    else
      return luaL_error((__int64)a1, "stack overflow");
  }
  return result;
}
