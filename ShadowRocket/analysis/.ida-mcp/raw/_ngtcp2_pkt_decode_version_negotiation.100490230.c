// _ngtcp2_pkt_decode_version_negotiation @ 0x100490230
unsigned __int64 __fastcall ngtcp2_pkt_decode_version_negotiation(
        _DWORD *a1,
        unsigned int *uint32be,
        unsigned __int64 a3)
{
  unsigned int *v4; // x20
  _DWORD *v5; // x21

  if ( (a3 & 3) != 0 )
    sub_10052B2C8();
  if ( a3 )
  {
    v4 = (unsigned int *)((char *)uint32be + a3);
    do
    {
      v5 = a1 + 1;
      uint32be = ngtcp2_get_uint32be(a1, uint32be);
      a1 = v5;
    }
    while ( uint32be != v4 );
  }
  return a3 >> 2;
}
