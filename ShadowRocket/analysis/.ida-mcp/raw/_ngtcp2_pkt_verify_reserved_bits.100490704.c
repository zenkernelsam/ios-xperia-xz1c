// _ngtcp2_pkt_verify_reserved_bits @ 0x100490704
__int64 __fastcall ngtcp2_pkt_verify_reserved_bits(int a1)
{
  int v1; // w8

  if ( (a1 & 0x80u) != 0 )
    v1 = 12;
  else
    v1 = 24;
  if ( (v1 & a1) != 0 )
    return 4294967093LL;
  else
    return 0;
}
