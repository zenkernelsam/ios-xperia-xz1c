// _lua_settable @ 0x10041f684
__int64 __fastcall lua_settable(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 result; // x0

  v3 = sub_10041E7F8(a1, a2);
  result = luaV_settable(a1, v3, *(_QWORD *)(a1 + 16) - 32LL, *(_QWORD *)(a1 + 16) - 16LL);
  *(_QWORD *)(a1 + 16) -= 32LL;
  return result;
}
