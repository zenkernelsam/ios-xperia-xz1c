// _tcp_eff_send_mss_netif @ 0x1004436f8
__int64 __fastcall tcp_eff_send_mss_netif(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned int destination_mtu; // w0
  unsigned int v6; // w8
  unsigned int v7; // w8

  if ( a3 && *(_BYTE *)(a3 + 20) == 6 )
  {
    destination_mtu = nd6_get_destination_mtu(a3, a2);
    if ( !destination_mtu )
      return a1;
  }
  else
  {
    if ( !a2 )
      return a1;
    destination_mtu = *(unsigned __int16 *)(a2 + 200);
    if ( !*(_WORD *)(a2 + 200) )
      return a1;
    if ( !a3 )
      goto LABEL_10;
  }
  if ( *(_BYTE *)(a3 + 20) != 6 )
  {
LABEL_10:
    v6 = 40;
    goto LABEL_11;
  }
  v6 = 60;
LABEL_11:
  if ( v6 >= destination_mtu )
    v7 = 0;
  else
    v7 = (unsigned __int16)(destination_mtu - v6);
  if ( v7 >= (unsigned int)a1 )
    return (unsigned int)a1;
  else
    return v7;
}
