// _lua_upvalueid @ 0x10042022c
__int64 __fastcall lua_upvalueid(__int64 a1, __int64 a2, int a3)
{
  __int64 v6; // x0

  v6 = sub_10041E7F8(a1, a2);
  if ( (*(_DWORD *)(v6 + 8) & 0x3F) == 0x26 )
    return *(_QWORD *)v6 + 16LL * a3 + 16;
  if ( (*(_DWORD *)(v6 + 8) & 0x3F) == 6 )
    return *(_QWORD *)(*(_QWORD *)sub_10041E7F8(a1, a2) + 8LL * a3 + 24);
  return 0;
}
