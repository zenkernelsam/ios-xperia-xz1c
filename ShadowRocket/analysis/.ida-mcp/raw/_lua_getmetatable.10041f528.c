// _lua_getmetatable @ 0x10041f528
__int64 __fastcall lua_getmetatable(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 *v4; // x8
  __int64 v5; // x8
  __int64 v6; // x9

  v3 = sub_10041E7F8(a1, a2);
  if ( (*(_DWORD *)(v3 + 8) & 0xF) == 7 )
  {
    v4 = (__int64 *)(*(_QWORD *)v3 + 16LL);
  }
  else if ( (*(_DWORD *)(v3 + 8) & 0xF) == 5 )
  {
    v4 = (__int64 *)(*(_QWORD *)v3 + 40LL);
  }
  else
  {
    v4 = (__int64 *)(*(_QWORD *)(a1 + 24) + 8LL * (*(_DWORD *)(v3 + 8) & 0xF) + 440);
  }
  v5 = *v4;
  if ( !v5 )
    return 0;
  v6 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v6 = v5;
  *(_DWORD *)(v6 + 8) = 69;
  *(_QWORD *)(a1 + 16) += 16LL;
  return 1;
}
