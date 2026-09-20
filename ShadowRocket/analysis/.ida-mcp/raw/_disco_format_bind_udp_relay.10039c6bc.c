// _disco_format_bind_udp_relay @ 0x10039c6bc
__int64 __fastcall disco_format_bind_udp_relay(__int64 a1, unsigned __int64 a2, int a3, __int64 a4)
{
  bool v5; // zf
  __int64 v6; // x8
  __int128 v8; // q0
  __int128 v9; // q0

  v5 = (unsigned int)(a3 - 7) < 0xFFFFFFFD || a1 == 0 || a4 == 0;
  if ( v5 || *(_BYTE *)(a4 + 3) )
    return 0;
  v6 = 0;
  if ( a2 >= 0x4A && *(_DWORD *)(a4 + 4) )
  {
    *(_BYTE *)a1 = a3;
    *(_BYTE *)(a1 + 1) = 0;
    *(_DWORD *)(a1 + 2) = bswap32(*(_DWORD *)a4);
    *(_DWORD *)(a1 + 6) = bswap32(*(_DWORD *)(a4 + 4));
    v8 = *(_OWORD *)(a4 + 8);
    *(_OWORD *)(a1 + 26) = *(_OWORD *)(a4 + 24);
    *(_OWORD *)(a1 + 10) = v8;
    v9 = *(_OWORD *)(a4 + 40);
    *(_OWORD *)(a1 + 58) = *(_OWORD *)(a4 + 56);
    *(_OWORD *)(a1 + 42) = v9;
    return 74;
  }
  return v6;
}
