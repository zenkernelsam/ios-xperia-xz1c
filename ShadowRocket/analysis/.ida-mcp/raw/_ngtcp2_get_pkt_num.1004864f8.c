// _ngtcp2_get_pkt_num @ 0x1004864f8
__int64 __fastcall ngtcp2_get_pkt_num(unsigned __int16 *a1, __int64 a2)
{
  __int64 v3; // x0

  if ( a2 > 2 )
  {
    if ( a2 == 3 )
      return bswap32(*a1 | (*((unsigned __int8 *)a1 + 2) << 16)) >> 8;
    if ( a2 == 4 )
      return bswap32(*(_DWORD *)a1);
  }
  else
  {
    if ( a2 == 1 )
      return *(unsigned __int8 *)a1;
    if ( a2 == 2 )
      return bswap32(*a1) >> 16;
  }
  v3 = ngtcp2_unreachable_fail("ngtcp2_conv.c", 117, "ngtcp2_get_pkt_num");
  return ngtcp2_put_uint32be(v3);
}
