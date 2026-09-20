// _lua_gettable @ 0x10041f278
__int64 __fastcall lua_gettable(__int64 a1, __int64 a2)
{
  __int64 v3; // x0

  v3 = sub_10041E7F8(a1, a2);
  luaV_gettable(a1, v3, *(_QWORD *)(a1 + 16) - 16LL, *(_QWORD *)(a1 + 16) - 16LL);
  return *(_DWORD *)(*(_QWORD *)(a1 + 16) - 8LL) & 0xF;
}
