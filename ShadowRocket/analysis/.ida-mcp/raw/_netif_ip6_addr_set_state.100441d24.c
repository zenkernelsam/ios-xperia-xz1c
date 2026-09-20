// _netif_ip6_addr_set_state @ 0x100441d24
__int64 __fastcall netif_ip6_addr_set_state(__int64 result, int a2, int a3)
{
  __int64 v3; // x20
  int v4; // w8
  char v5; // w19
  __int64 v6; // x21

  v3 = result + 152;
  v4 = *(unsigned __int8 *)(result + 152 + a2);
  if ( v4 != a3 )
  {
    v5 = a3;
    v6 = a2;
    if ( (a3 & 0x10) == 0 && (v4 & 0x10) != 0 )
      result = tcp_netif_ip_addr_changed(result + 24LL * a2 + 80, 0);
    *(_BYTE *)(v3 + v6) = v5;
  }
  return result;
}
