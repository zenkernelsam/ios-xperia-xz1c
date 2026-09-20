// _wireguard_check_replay @ 0x1003a9bd4
__int64 __fastcall wireguard_check_replay(__int64 a1, __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v4; // x10
  unsigned __int64 v5; // x9
  int v6; // w9
  unsigned __int64 v7; // x8
  int v8; // w9
  int v9; // w8

  v2 = a2 + 1;
  if ( a2 == -1 )
    return 0;
  v4 = *(_QWORD *)(a1 + 128);
  v5 = v2 - v4;
  if ( v2 <= v4 )
  {
    v7 = v4 - v2;
    if ( v7 > 0x1F )
      return 0;
    v8 = *(_DWORD *)(a1 + 120);
    v9 = 1 << v7;
    if ( (v8 & v9) != 0 )
      return 0;
    *(_DWORD *)(a1 + 120) = v8 | v9;
  }
  else
  {
    if ( v5 > 0x1F )
      v6 = 1;
    else
      v6 = (*(_DWORD *)(a1 + 120) << v5) | 1;
    *(_DWORD *)(a1 + 120) = v6;
    *(_QWORD *)(a1 + 128) = v2;
  }
  return 1;
}
