// _get_peer_keypair_for_idx @ 0x1003a9c48
__int64 __fastcall get_peer_keypair_for_idx(__int64 a1, int a2)
{
  __int64 v2; // x8

  v2 = a1 + 120;
  if ( *(_BYTE *)(a1 + 120) != 1 || *(_DWORD *)(a1 + 256) != a2 )
  {
    if ( *(_BYTE *)(a1 + 408) == 1 && *(_DWORD *)(a1 + 544) == a2 )
    {
      return a1 + 408;
    }
    else if ( *(_BYTE *)(a1 + 264) == 1 && *(_DWORD *)(a1 + 400) == a2 )
    {
      return a1 + 264;
    }
    else
    {
      return 0;
    }
  }
  return v2;
}
