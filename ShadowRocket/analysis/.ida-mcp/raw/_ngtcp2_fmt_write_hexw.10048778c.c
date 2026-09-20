// _ngtcp2_fmt_write_hexw @ 0x10048778c
__int64 __fastcall ngtcp2_fmt_write_hexw(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v6; // x0
  __int64 v7; // x2

  v6 = ngtcp2_encode_uint_hexlen(a2);
  v7 = a3 - v6;
  if ( a3 > v6 )
    a1 = ngtcp2_setmem(a1, 48, v7);
  return ngtcp2_encode_uint_hex(a1, a2, v7);
}
