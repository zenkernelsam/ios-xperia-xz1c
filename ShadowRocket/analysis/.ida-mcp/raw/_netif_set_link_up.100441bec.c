// _netif_set_link_up @ 0x100441bec
__int64 __fastcall netif_set_link_up(__int64 result)
{
  if ( result )
  {
    if ( (*(_BYTE *)(result + 211) & 4) == 0 )
    {
      *(_BYTE *)(result + 211) |= 4u;
      return nd6_restart_netif(result);
    }
  }
  return result;
}
