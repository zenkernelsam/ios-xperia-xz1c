// _ngtcp2_pkt_get_type_long @ 0x10048e128
__int64 __fastcall ngtcp2_pkt_get_type_long(int a1, unsigned int a2)
{
  int v2; // w8
  char v3; // w9
  unsigned int v4; // w8

  v2 = (a2 >> 4) & 3;
  v3 = v2 | 0x10;
  v4 = 0x12111013u >> (8 * v2);
  if ( a1 != 1798521807 )
    LOBYTE(v4) = 0;
  if ( a1 == 1 )
    LOBYTE(v4) = v3;
  return (unsigned __int8)v4;
}
