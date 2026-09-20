// _nghttp3_qpack_decoder_write_section_ack @ 0x10046baf0
__int64 __fastcall nghttp3_qpack_decoder_write_section_ack(_QWORD *a1, __int64 a2)
{
  __int64 v4; // x21
  __int64 result; // x0
  unsigned __int64 v6; // x8
  bool v7; // cf
  unsigned __int64 v8; // x8
  __int64 v9; // x1
  unsigned __int64 v10; // x9
  _BYTE *v11; // x8
  unsigned __int64 v12; // x10
  _BYTE *v13; // x8
  _BYTE *v14; // x9
  unsigned __int64 v15; // x10
  unsigned __int64 v16; // x8
  unsigned __int64 v17; // x8

  if ( a1[37] <= 0x64u )
    v4 = 100;
  else
    v4 = a1[37];
  if ( nghttp3_buf_len((__int64)(a1 + 32)) > (unsigned __int64)(20 * v4) )
    return 4294967188LL;
  v6 = *(_QWORD *)(a2 + 144);
  v7 = v6 >= 0x7F;
  v8 = v6 - 127;
  if ( v7 )
  {
    v9 = 2;
    if ( v8 >= 0x80 )
    {
      do
      {
        v10 = v8 >> 14;
        v8 >>= 7;
        ++v9;
      }
      while ( v10 );
    }
  }
  else
  {
    v9 = 1;
  }
  result = sub_100469B74(a1 + 32, v9, a1[6]);
  if ( !(_DWORD)result )
  {
    v11 = (_BYTE *)a1[35];
    *v11 = 0x80;
    v12 = *(_QWORD *)(a2 + 144);
    if ( v12 > 0x7E )
    {
      *v11 = -1;
      v14 = v11 + 1;
      v15 = v12 - 127;
      if ( v15 >= 0x80 )
      {
        do
        {
          *v14++ = v15 | 0x80;
          v16 = v15 >> 14;
          v15 >>= 7;
        }
        while ( v16 );
        v11 = v14 - 1;
      }
      v13 = v11 + 2;
      *v14 = v15;
    }
    else
    {
      *v11 = v12 | 0x80;
      v13 = v11 + 1;
    }
    a1[35] = v13;
    v17 = *(_QWORD *)(a2 + 152);
    result = 0;
    if ( a1[36] < v17 )
      a1[36] = v17;
  }
  return result;
}
