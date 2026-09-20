// _netif_ip6_addr_set @ 0x100441c28
__int64 __fastcall netif_ip6_addr_set(__int64 a1, __int64 a2, unsigned int *a3)
{
  return netif_ip6_addr_set_parts(a1, a2, *a3, a3[1], a3[2], a3[3]);
}
