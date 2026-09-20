// _nghttp3_qpack_huffman_decode @ 0x10046c0a0
__int64 __fastcall nghttp3_qpack_huffman_decode(
        unsigned __int16 *a1,
        _BYTE *a2,
        unsigned __int8 *a3,
        __int64 a4,
        int a5)
{
  __int64 v5; // x10
  _BYTE *v6; // x8
  char v7; // w11
  unsigned int v8; // t1
  unsigned __int16 *v9; // x12
  __int64 v10; // x10
  unsigned __int16 *v11; // x12
  char v12; // w11
  _BYTE *v13; // x8

  v5 = *a1;
  if ( a4 )
  {
    v6 = a2;
    do
    {
      v8 = *a3++;
      v7 = v8;
      v9 = (unsigned __int16 *)((char *)&qpack_huffman_decode_table + 64 * v5 + (((unsigned __int64)v8 >> 2) & 0x3C));
      v10 = *v9;
      if ( (v9[1] & 2) != 0 )
        *v6++ = *((_BYTE *)v9 + 3);
      v11 = (unsigned __int16 *)((char *)&qpack_huffman_decode_table + 64 * v10 + 4 * (v7 & 0xF));
      v5 = *v11;
      v12 = *((_BYTE *)v11 + 2);
      if ( (v12 & 2) != 0 )
        *v6++ = *((_BYTE *)v11 + 3);
      --a4;
    }
    while ( a4 );
  }
  else
  {
    v12 = *((_BYTE *)a1 + 2);
    v6 = a2;
  }
  *a1 = v5;
  *((_BYTE *)a1 + 2) = v12;
  v13 = (_BYTE *)(v6 - a2);
  if ( (v12 & 1) != 0 || a5 == 0 )
    return (__int64)v13;
  else
    return -108;
}
