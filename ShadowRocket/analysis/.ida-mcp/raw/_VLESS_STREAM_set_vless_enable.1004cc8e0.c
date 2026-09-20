// _VLESS_STREAM_set_vless_enable @ 0x1004cc8e0
__int64 __fastcall VLESS_STREAM_set_vless_enable(__int64 result, int a2)
{
  unsigned int v2; // w8

  if ( result )
  {
    v2 = *(_DWORD *)(result + 40) & 0xFFFFF8FF;
    if ( a2 )
      *(_DWORD *)(result + 56) = 0;
    *(_DWORD *)(result + 40) = (v2 | ((a2 != 0) << 9) | ((a2 != 0) << 8)) ^ 0x200;
    *(_WORD *)(result + 44) = 0;
    *(_BYTE *)(result + 46) = 0;
  }
  return result;
}
