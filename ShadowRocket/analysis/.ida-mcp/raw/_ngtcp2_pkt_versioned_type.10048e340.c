// _ngtcp2_pkt_versioned_type @ 0x10048e340
__int64 __fastcall ngtcp2_pkt_versioned_type(int a1, int a2)
{
  unsigned int v2; // w8
  __int64 v4; // x0

  v2 = a2 - 16;
  if ( a1 == 1798521807 )
  {
    if ( v2 < 4 )
      return (unsigned __int8)(0x30201u >> (8 * v2));
    ngtcp2_unreachable_fail("ngtcp2_pkt.c", 2562, "ngtcp2_pkt_versioned_type");
  }
  else if ( v2 < 4 )
  {
    return (unsigned __int8)v2;
  }
  v4 = ngtcp2_unreachable_fail("ngtcp2_pkt.c", 2579, "ngtcp2_pkt_versioned_type");
  return ngtcp2_pkt_encode_hd_short(v4);
}
