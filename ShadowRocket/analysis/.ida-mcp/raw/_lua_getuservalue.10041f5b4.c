// _lua_getuservalue @ 0x10041f5b4
__int64 __fastcall lua_getuservalue(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 v4; // x8
  __int64 v5; // x9
  __int64 v6; // x8

  v3 = sub_10041E7F8(a1, a2);
  v4 = *(_QWORD *)(a1 + 16);
  v5 = *(_QWORD *)v3;
  *(_QWORD *)v4 = *(_QWORD *)(*(_QWORD *)v3 + 32LL);
  *(_DWORD *)(v4 + 8) = *(unsigned __int8 *)(v5 + 10);
  v6 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)(a1 + 16) = v6 + 16;
  return *(_DWORD *)(v6 + 8) & 0xF;
}
