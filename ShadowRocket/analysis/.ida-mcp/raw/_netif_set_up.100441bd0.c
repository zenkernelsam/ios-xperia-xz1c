// _netif_set_up @ 0x100441bd0
__int64 __fastcall netif_set_up(__int64 result)
{
  if ( result )
  {
    if ( (*(_BYTE *)(result + 211) & 1) == 0 )
    {
      *(_BYTE *)(result + 211) |= 1u;
      return nd6_restart_netif(result);
    }
  }
  return result;
}
