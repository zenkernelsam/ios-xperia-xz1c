// _wireguard_tai64n_now @ 0x1003a2984
__int64 __fastcall wireguard_tai64n_now(__int64 a1)
{
  __int64 result; // x0
  int v3; // w8
  __darwin_time_t tv_sec; // x9
  __darwin_time_t v5; // x9
  timespec v6; // [xsp+0h] [xbp-20h] BYREF

  if ( (unsigned int)sub_10051E77C(2, 10, 0, 0) )
  {
    result = clock_gettime(_CLOCK_REALTIME, &v6);
    tv_sec = v6.tv_sec;
    HIBYTE(v3) = BYTE3(v6.tv_nsec);
  }
  else
  {
    result = gettimeofday((timeval *)&v6, 0);
    tv_sec = v6.tv_sec;
    v3 = 1000 * LODWORD(v6.tv_nsec);
  }
  v5 = tv_sec + 0x4000000000000025LL;
  *(_DWORD *)(a1 + 4) = bswap32(v5);
  *(_BYTE *)(a1 + 3) = BYTE4(v5);
  *(_BYTE *)(a1 + 2) = BYTE5(v5);
  *(_BYTE *)(a1 + 1) = BYTE6(v5);
  *(_BYTE *)a1 = HIBYTE(v5);
  *(_BYTE *)(a1 + 11) = 0;
  *(_WORD *)(a1 + 9) = 0;
  *(_BYTE *)(a1 + 8) = HIBYTE(v3);
  return result;
}
