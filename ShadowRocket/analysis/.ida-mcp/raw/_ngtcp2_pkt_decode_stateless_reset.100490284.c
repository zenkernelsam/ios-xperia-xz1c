// _ngtcp2_pkt_decode_stateless_reset @ 0x100490284
__n128 __fastcall ngtcp2_pkt_decode_stateless_reset(__n128 *a1, unsigned __int64 a2, unsigned __int64 a3)
{
  __n128 result; // q0

  if ( a3 >= 0x15 )
  {
    a1[1].n128_u64[0] = a2;
    a1[1].n128_u64[1] = a3 - 16;
    result = *(__n128 *)(a2 + a3 - 16);
    *a1 = result;
  }
  return result;
}
