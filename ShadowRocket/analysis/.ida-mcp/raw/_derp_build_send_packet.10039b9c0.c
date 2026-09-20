// _derp_build_send_packet @ 0x10039b9c0
__int64 __fastcall derp_build_send_packet(__int64 a1, size_t a2, __int128 *a3, void *__src, size_t __n)
{
  __int64 v5; // x5
  size_t v6; // x19
  __int128 v7; // q0

  v5 = 0;
  if ( __n <= 0x10000 )
  {
    v6 = __n + 37;
    if ( __n + 37 <= a2 )
    {
      *(_WORD *)a1 = 4;
      *(_BYTE *)(a1 + 2) = (unsigned int)(__n + 32) >> 16;
      *(_BYTE *)(a1 + 3) = (unsigned __int16)(__n + 32) >> 8;
      *(_BYTE *)(a1 + 4) = __n + 32;
      v7 = *a3;
      *(_OWORD *)(a1 + 21) = a3[1];
      *(_OWORD *)(a1 + 5) = v7;
      memcpy((void *)(a1 + 37), __src, __n);
      return v6;
    }
  }
  return v5;
}
