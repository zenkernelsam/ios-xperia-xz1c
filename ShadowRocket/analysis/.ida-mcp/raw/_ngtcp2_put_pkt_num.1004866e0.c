// _ngtcp2_put_pkt_num @ 0x1004866e0
__int64 __fastcall ngtcp2_put_pkt_num(_BYTE *a1, unsigned int a2, __int64 a3)
{
  unsigned int *v3; // x1
  __int64 v5; // x0
  __int16 v6; // [xsp+6h] [xbp-Ah] BYREF
  unsigned int v7; // [xsp+8h] [xbp-8h] BYREF
  unsigned int v8; // [xsp+Ch] [xbp-4h] BYREF

  if ( a3 > 2 )
  {
    if ( a3 == 3 )
    {
      v7 = bswap32(a2);
      v3 = (unsigned int *)((char *)&v7 + 1);
      return ngtcp2_cpymem(a1, v3, a3);
    }
    if ( a3 == 4 )
    {
      v8 = bswap32(a2);
      v3 = &v8;
      return ngtcp2_cpymem(a1, v3, a3);
    }
LABEL_12:
    v5 = ngtcp2_unreachable_fail("ngtcp2_conv.c", 190, "ngtcp2_put_pkt_num");
    return ngtcp2_get_uvarintlen(v5);
  }
  if ( a3 == 1 )
  {
    *a1 = a2;
    return (__int64)(a1 + 1);
  }
  if ( a3 != 2 )
    goto LABEL_12;
  v6 = bswap32(a2) >> 16;
  v3 = (unsigned int *)&v6;
  return ngtcp2_cpymem(a1, v3, a3);
}
