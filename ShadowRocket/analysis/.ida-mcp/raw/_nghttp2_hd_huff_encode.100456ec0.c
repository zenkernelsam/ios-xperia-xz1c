// _nghttp2_hd_huff_encode @ 0x100456ec0
__int64 __fastcall nghttp2_hd_huff_encode(__int64 a1, unsigned __int8 *a2, __int64 a3)
{
  unsigned __int8 *v3; // x20
  unsigned __int64 v5; // x22
  __int64 v6; // x21
  unsigned __int8 *v7; // x23
  __int64 v8; // x8
  unsigned __int64 v9; // x9
  int v10; // t1
  __int64 result; // x0

  if ( a3 )
  {
    v3 = a2;
    v5 = 0;
    v6 = 0;
    v7 = &a2[a3];
    v8 = *(_QWORD *)(a1 + 8);
    v9 = *(_QWORD *)(v8 + 16) - *(_QWORD *)(v8 + 32);
    do
    {
      v10 = *v3++;
      v6 |= (unsigned __int64)huff_sym_table[2 * v10 + 1] << (32 - (unsigned __int8)v5);
      v5 += huff_sym_table[2 * v10];
      if ( v5 >= 0x20 )
      {
        if ( v9 <= 3 )
        {
          while ( 1 )
          {
            result = nghttp2_bufs_addb(a1, SHIBYTE(v6));
            if ( (_DWORD)result )
              return result;
            v6 <<= 8;
            v5 -= 8LL;
            if ( v5 <= 7 )
            {
              v8 = *(_QWORD *)(a1 + 8);
              v9 = *(_QWORD *)(v8 + 16) - *(_QWORD *)(v8 + 32);
              goto LABEL_9;
            }
          }
        }
        **(_DWORD **)(v8 + 32) = bswap32(HIDWORD(v6));
        v8 = *(_QWORD *)(a1 + 8);
        *(_QWORD *)(v8 + 32) += 4LL;
        v9 -= 4LL;
        v6 <<= 32;
        v5 -= 32LL;
      }
LABEL_9:
      ;
    }
    while ( v3 != v7 );
    if ( v5 >= 8 )
    {
      do
      {
        result = nghttp2_bufs_addb(a1, SHIBYTE(v6));
        if ( (_DWORD)result )
          return result;
        v6 <<= 8;
        v5 -= 8LL;
      }
      while ( v5 > 7 );
    }
    if ( v5 )
    {
      result = nghttp2_bufs_addb(a1, HIBYTE(v6) | (unsigned __int8)~(unsigned __int8)(-1 << (8 - v5)));
      if ( (_DWORD)result )
        return result;
    }
  }
  return 0;
}
