// _disco_format_allocate_udp_relay_request @ 0x10039c740
__int64 __fastcall disco_format_allocate_udp_relay_request(__int64 a1, unsigned __int64 a2, __int128 *a3)
{
  __int64 v3; // x8
  __int128 v4; // q0
  __int128 v5; // q0

  v3 = 0;
  if ( a2 >= 0x46 && a1 && a3 )
  {
    if ( *((_DWORD *)a3 + 16) )
    {
      *(_WORD *)a1 = 8;
      v4 = *a3;
      *(_OWORD *)(a1 + 18) = a3[1];
      *(_OWORD *)(a1 + 2) = v4;
      v5 = a3[2];
      *(_OWORD *)(a1 + 50) = a3[3];
      *(_OWORD *)(a1 + 34) = v5;
      *(_DWORD *)(a1 + 66) = bswap32(*((_DWORD *)a3 + 16));
      return 70;
    }
    else
    {
      return 0;
    }
  }
  return v3;
}
