// _inet_chksum @ 0x10043d7f8
__int64 __fastcall inet_chksum(
        __int64 *a1,
        __int64 a2,
        __n128 a3,
        __n128 a4,
        __n128 a5,
        uint64x2_t a6,
        __n128 a7,
        __n128 a8,
        __n128 a9,
        __n128 a10)
{
  __int64 *v11[3]; // [xsp+0h] [xbp-20h] BYREF
  int v12; // [xsp+18h] [xbp-8h]

  v11[0] = 0;
  v11[1] = 0;
  v11[2] = a1;
  v12 = a2;
  return (unsigned __int16)~lwip_cpu_in_cksum_mbuf(v11, a2, 0, 0, a3, a4, a5, a6, a7, a8, a9, a10);
}
