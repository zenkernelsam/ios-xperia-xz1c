// _nghttp3_qpack_decoder_write_decoder @ 0x10046bc6c
__int64 *__fastcall nghttp3_qpack_decoder_write_decoder(_QWORD *a1, __int64 a2)
{
  unsigned __int64 v4; // x8
  unsigned __int64 v5; // x9
  unsigned __int64 v6; // x23
  unsigned __int64 v7; // x8
  __int64 v8; // x22
  unsigned __int64 v9; // x21
  __int64 v10; // x21
  __int64 v11; // x22
  __int64 v12; // x0
  _BYTE *v13; // x9
  _BYTE *v14; // x8
  unsigned __int64 v15; // x10
  unsigned __int64 v16; // x9
  unsigned __int64 v18; // x9

  v4 = a1[36];
  v5 = a1[12];
  v6 = v5 - v4;
  if ( v5 <= v4 )
  {
    v6 = 0;
    v8 = 0;
  }
  else
  {
    v7 = v6 - 63;
    if ( v6 >= 0x3F )
    {
      v8 = 2;
      if ( v7 >= 0x80 )
      {
        do
        {
          v18 = v7 >> 14;
          v7 >>= 7;
          ++v8;
        }
        while ( v18 );
      }
    }
    else
    {
      v8 = 1;
    }
  }
  v9 = nghttp3_buf_left(a2);
  if ( v9 < nghttp3_buf_len((__int64)(a1 + 32)) + v8 )
    sub_100527128();
  if ( nghttp3_buf_len((__int64)(a1 + 32)) )
  {
    v10 = *(_QWORD *)(a2 + 24);
    v11 = a1[34];
    v12 = nghttp3_buf_len((__int64)(a1 + 32));
    *(_QWORD *)(a2 + 24) = nghttp3_cpymem(v10, v11, v12);
  }
  if ( v6 )
  {
    v13 = *(_BYTE **)(a2 + 24);
    v14 = v13 + 1;
    if ( v6 > 0x3E )
    {
      *v13 = 63;
      v15 = v6 - 63;
      if ( v6 - 63 >= 0x80 )
      {
        do
        {
          *v14++ = v15 | 0x80;
          v16 = v15 >> 14;
          v15 >>= 7;
        }
        while ( v16 );
        v13 = v14 - 1;
      }
      *v14 = v15;
      v14 = v13 + 2;
    }
    else
    {
      *v13 = v6;
    }
    *(_QWORD *)(a2 + 24) = v14;
    a1[36] = a1[12];
  }
  return nghttp3_buf_reset(a1 + 32);
}
