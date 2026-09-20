// _derp_parse_server_key @ 0x10039bac0
__int64 __fastcall derp_parse_server_key(__int64 a1, _OWORD *a2)
{
  __int64 v2; // x8
  __int128 v4; // q1

  if ( *(_DWORD *)a1 != 1 )
    return 0;
  if ( *(_DWORD *)(a1 + 4) < 0x28u )
    return 0;
  v2 = *(_QWORD *)(a1 + 8);
  if ( !v2 || *(_QWORD *)v2 != 0x91949FF050524544LL )
    return 0;
  v4 = *(_OWORD *)(v2 + 24);
  *a2 = *(_OWORD *)(v2 + 8);
  a2[1] = v4;
  return 1;
}
