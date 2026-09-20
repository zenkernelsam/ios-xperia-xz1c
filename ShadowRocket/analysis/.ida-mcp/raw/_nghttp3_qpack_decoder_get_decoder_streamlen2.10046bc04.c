// _nghttp3_qpack_decoder_get_decoder_streamlen2 @ 0x10046bc04
__int64 __fastcall nghttp3_qpack_decoder_get_decoder_streamlen2(__int64 a1)
{
  unsigned __int64 v1; // x8
  unsigned __int64 v2; // x9
  bool v3; // cf
  unsigned __int64 v4; // x8
  unsigned __int64 v5; // x8
  __int64 v6; // x19
  unsigned __int64 v8; // x9

  v1 = *(_QWORD *)(a1 + 288);
  v2 = *(_QWORD *)(a1 + 96);
  v3 = v2 >= v1;
  v4 = v2 - v1;
  if ( v4 != 0 && v3 )
  {
    v3 = v4 >= 0x3F;
    v5 = v4 - 63;
    if ( v3 )
    {
      v6 = 2;
      if ( v5 >= 0x80 )
      {
        do
        {
          v8 = v5 >> 14;
          v5 >>= 7;
          ++v6;
        }
        while ( v8 );
      }
    }
    else
    {
      v6 = 1;
    }
  }
  else
  {
    v6 = 0;
  }
  return nghttp3_buf_len(a1 + 256) + v6;
}
