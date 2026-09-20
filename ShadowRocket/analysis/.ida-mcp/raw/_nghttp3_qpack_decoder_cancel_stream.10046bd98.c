// _nghttp3_qpack_decoder_cancel_stream @ 0x10046bd98
__int64 __fastcall nghttp3_qpack_decoder_cancel_stream(_QWORD *a1, unsigned __int64 a2)
{
  __int64 v4; // x21
  __int64 result; // x0
  unsigned __int64 v6; // x21
  __int64 v7; // x1
  unsigned __int64 v8; // x8
  unsigned __int64 v9; // x9
  _BYTE *v10; // x9
  _BYTE *v11; // x9
  _BYTE *v12; // x8
  unsigned __int64 v13; // x9

  if ( (a2 & 0x8000000000000000LL) != 0 )
    sub_100527178();
  if ( a2 >> 62 )
    sub_100527150();
  if ( a1[37] <= 0x64u )
    v4 = 100;
  else
    v4 = a1[37];
  if ( nghttp3_buf_len((__int64)(a1 + 32)) > (unsigned __int64)(20 * v4) )
    return 4294967188LL;
  v6 = a2 - 63;
  if ( a2 >= 0x3F )
  {
    v7 = 2;
    if ( v6 >= 0x80 )
    {
      v8 = a2 - 63;
      do
      {
        v9 = v8 >> 14;
        v8 >>= 7;
        ++v7;
      }
      while ( v9 );
    }
  }
  else
  {
    v7 = 1;
  }
  result = sub_100469B74(a1 + 32, v7, a1[6]);
  if ( !(_DWORD)result )
  {
    v10 = (_BYTE *)a1[35];
    if ( a2 > 0x3E )
    {
      *v10 = 127;
      v12 = v10 + 1;
      if ( v6 >= 0x80 )
      {
        do
        {
          *v12++ = v6 | 0x80;
          v13 = v6 >> 14;
          v6 >>= 7;
        }
        while ( v13 );
        v10 = v12 - 1;
      }
      v11 = v10 + 2;
      *v12 = v6;
    }
    else
    {
      *v10 = a2 | 0x40;
      v11 = v10 + 1;
    }
    result = 0;
    a1[35] = v11;
  }
  return result;
}
