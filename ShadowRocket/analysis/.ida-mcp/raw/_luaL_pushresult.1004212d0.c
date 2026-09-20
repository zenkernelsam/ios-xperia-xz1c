// _luaL_pushresult @ 0x1004212d0
__int64 __fastcall luaL_pushresult(__int64 a1)
{
  __int64 v2; // x19
  __int64 result; // x0

  v2 = *(_QWORD *)(a1 + 24);
  result = lua_pushlstring(v2, *(void **)a1, *(_QWORD *)(a1 + 16));
  if ( *(_QWORD *)a1 != a1 + 32 )
  {
    lua_rotate(v2, 4294967294LL, -1);
    return lua_settop(v2, 0xFFFFFFFE);
  }
  return result;
}
