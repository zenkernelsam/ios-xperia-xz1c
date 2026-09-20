// _endpoint_get_peer_by_index @ 0x10039cc48
__int64 __fastcall endpoint_get_peer_by_index(__int64 a1, unsigned int a2)
{
  __int64 v2; // x8
  int v3; // w8

  v2 = 0;
  if ( a1 && a2 <= 0x3F )
  {
    v3 = *(_DWORD *)(a1 + 263680);
    if ( v3 >= 1 && v3 > a2 )
      return a1 + 4120LL * a2;
    else
      return 0;
  }
  return v2;
}
