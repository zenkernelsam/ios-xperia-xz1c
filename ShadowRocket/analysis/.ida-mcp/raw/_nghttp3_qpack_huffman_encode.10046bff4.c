// _nghttp3_qpack_huffman_encode @ 0x10046bff4
_BYTE *__fastcall nghttp3_qpack_huffman_encode(_BYTE *result, unsigned __int8 *a2, __int64 a3)
{
  unsigned __int64 v3; // x9
  __int64 v4; // x8
  int v5; // t1

  if ( a3 )
  {
    v3 = 0;
    v4 = 0;
    do
    {
      v5 = *a2++;
      v4 |= (unsigned __int64)huffman_sym_table[2 * v5 + 1] << (32 - (unsigned __int8)v3);
      v3 += huffman_sym_table[2 * v5];
      if ( v3 >= 0x20 )
      {
        *(_DWORD *)result = bswap32(HIDWORD(v4));
        result += 4;
        v4 <<= 32;
        v3 -= 32LL;
      }
      --a3;
    }
    while ( a3 );
    if ( v3 >= 8 )
    {
      do
      {
        *result++ = HIBYTE(v4);
        v4 <<= 8;
        v3 -= 8LL;
      }
      while ( v3 > 7 );
    }
    if ( v3 )
      *result++ = HIBYTE(v4) | ~(-1 << (8 - v3));
  }
  return result;
}
