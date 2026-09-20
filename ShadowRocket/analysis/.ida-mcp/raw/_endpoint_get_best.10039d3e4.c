// _endpoint_get_best @ 0x10039d3e4
__int64 __fastcall endpoint_get_best(__int64 a1)
{
  unsigned int v2; // w8
  __int64 v3; // x8
  __int64 v4; // x20
  uint64_t v5; // x0

  if ( !a1 )
    return 0;
  v2 = *(_DWORD *)(a1 + 3948);
  if ( (v2 & 0x80000000) != 0 )
    return endpoint_select_best(a1);
  if ( (signed int)v2 >= *(_DWORD *)(a1 + 3944) )
    return endpoint_select_best(a1);
  v3 = a1 + 120LL * v2;
  if ( *(_BYTE *)(v3 + 216) != 1 )
    return endpoint_select_best(a1);
  v4 = v3 + 104;
  if ( (*(_BYTE *)(v3 + 217) & 1) == 0 && *(_DWORD *)v4 != 3 )
    return endpoint_select_best(a1);
  v5 = wireguard_sys_now_ns();
  if ( *(_BYTE *)(v4 + 112) != 1 )
    return endpoint_select_best(a1);
  if ( *(_DWORD *)v4 != 4 )
  {
    if ( (unsigned int)(*(_DWORD *)v4 - 1) <= 1 && *(_QWORD *)(v4 + 104) > v5 )
      return endpoint_select_best(a1);
    return v4;
  }
  if ( (*(_BYTE *)(v4 + 113) & 1) != 0 && *(_QWORD *)(v4 + 72) > v5 )
    return v4;
  return endpoint_select_best(a1);
}
