// _netif_set_down @ 0x100441ba8
__int64 __fastcall netif_set_down(__int64 result)
{
  if ( result )
  {
    if ( (*(_BYTE *)(result + 211) & 1) != 0 )
    {
      *(_BYTE *)(result + 211) &= ~1u;
      return nd6_cleanup_netif(result);
    }
  }
  return result;
}
