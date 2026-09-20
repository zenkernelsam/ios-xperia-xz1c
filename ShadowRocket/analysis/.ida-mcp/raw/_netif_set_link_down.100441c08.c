// _netif_set_link_down @ 0x100441c08
__int64 __fastcall netif_set_link_down(__int64 result)
{
  if ( result )
  {
    if ( (*(_BYTE *)(result + 211) & 4) != 0 )
    {
      *(_BYTE *)(result + 211) &= ~4u;
      *(_WORD *)(result + 202) = *(_WORD *)(result + 200);
    }
  }
  return result;
}
