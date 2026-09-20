// _netif_remove @ 0x100441af0
__int64 __fastcall netif_remove(__int64 result)
{
  __int64 v1; // x19
  int v2; // t1
  __int64 v3; // x20
  __int64 i; // x21
  __int64 *j; // x8

  if ( result )
  {
    v1 = result;
    v2 = *(_DWORD *)(result + 8);
    result += 8;
    if ( v2 )
      result = tcp_netif_ip_addr_changed(result, 0);
    v3 = v1 + 80;
    for ( i = 152; i != 155; ++i )
    {
      if ( (*(_BYTE *)(v1 + i) & 0x10) != 0 )
        result = tcp_netif_ip_addr_changed(v3, 0);
      v3 += 24;
    }
    if ( (*(_BYTE *)(v1 + 211) & 1) != 0 )
    {
      *(_BYTE *)(v1 + 211) &= ~1u;
      result = nd6_cleanup_netif(v1);
    }
    if ( netif_default == v1 )
      netif_default = 0;
    for ( j = &netif_list; *j != v1; j = (__int64 *)*j )
    {
      if ( !*j )
        return result;
    }
    *j = *(_QWORD *)v1;
  }
  return result;
}
