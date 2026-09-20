// _ngtcp2_encode_uint_hexlen @ 0x1004971a8
__int64 __fastcall ngtcp2_encode_uint_hexlen(unsigned __int64 a1)
{
  __int64 v1; // x8
  char v2; // w9
  unsigned __int64 v3; // x10

  if ( !a1 )
    return 1;
  v1 = 16;
  v2 = 56;
  while ( 1 )
  {
    v3 = a1 >> v2;
    if ( (unsigned __int8)(a1 >> v2) )
      break;
    v2 -= 8;
    v1 -= 2;
    if ( !v1 )
    {
      ngtcp2_unreachable_fail("ngtcp2_str.c", 98, "ngtcp2_encode_uint_hexlen");
      break;
    }
  }
  if ( (v3 & 0xF0) != 0 )
    return v1;
  else
    return v1 - 1;
}
