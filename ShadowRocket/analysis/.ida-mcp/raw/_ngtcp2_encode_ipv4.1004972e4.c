// _ngtcp2_encode_ipv4 @ 0x1004972e4
_BYTE *__fastcall ngtcp2_encode_ipv4(__int64 a1, unsigned __int8 *a2)
{
  _BYTE *result; // x0
  __int64 i; // x20

  result = (_BYTE *)ngtcp2_encode_uint(a1, *a2);
  for ( i = 1; i != 4; ++i )
  {
    *result = 46;
    result = (_BYTE *)ngtcp2_encode_uint(result + 1, a2[i]);
  }
  return result;
}
