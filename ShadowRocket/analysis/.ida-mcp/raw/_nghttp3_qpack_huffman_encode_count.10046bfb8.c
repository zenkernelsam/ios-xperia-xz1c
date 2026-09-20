// _nghttp3_qpack_huffman_encode_count @ 0x10046bfb8
unsigned __int64 __fastcall nghttp3_qpack_huffman_encode_count(unsigned __int8 *a1, __int64 a2)
{
  __int64 v2; // x8
  int v3; // t1

  if ( !a2 )
    return 0;
  v2 = 0;
  do
  {
    v3 = *a1++;
    v2 += huffman_sym_table[2 * v3];
    --a2;
  }
  while ( a2 );
  return (unsigned __int64)(v2 + 7) >> 3;
}
