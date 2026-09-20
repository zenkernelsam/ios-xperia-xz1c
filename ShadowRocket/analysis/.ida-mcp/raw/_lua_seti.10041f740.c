// _lua_seti @ 0x10041f740
__int64 __fastcall lua_seti(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x0
  __int64 v6; // x8
  __int64 v7; // x2
  __int64 result; // x0

  v5 = sub_10041E7F8(a1, a2);
  v6 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v6 = a3;
  *(_DWORD *)(v6 + 8) = 19;
  v7 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)(a1 + 16) = v7 + 16;
  result = luaV_settable(a1, v5, v7, v7 - 16);
  *(_QWORD *)(a1 + 16) -= 32LL;
  return result;
}
