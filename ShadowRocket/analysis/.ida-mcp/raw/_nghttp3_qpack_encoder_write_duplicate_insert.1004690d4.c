// _nghttp3_qpack_encoder_write_duplicate_insert @ 0x1004690d4
__int64 __fastcall nghttp3_qpack_encoder_write_duplicate_insert(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned __int64 v4; // x22
  unsigned __int64 v5; // x21
  __int64 v6; // x20
  unsigned __int64 v7; // x8
  unsigned __int64 v8; // x9
  __int64 result; // x0
  _BYTE *v10; // x9
  _BYTE *v11; // x8
  unsigned __int64 v12; // x9

  v4 = *(_QWORD *)(a1 + 96) + ~a3;
  v5 = v4 - 31;
  if ( v4 >= 0x1F )
  {
    v6 = 2;
    if ( v5 >= 0x80 )
    {
      v7 = v4 - 31;
      do
      {
        v8 = v7 >> 14;
        v7 >>= 7;
        ++v6;
      }
      while ( v8 );
    }
  }
  else
  {
    v6 = 1;
  }
  result = sub_100469B74(a2, v6, *(_QWORD *)(a1 + 48));
  if ( !(_DWORD)result )
  {
    v10 = *(_BYTE **)(a2 + 24);
    v11 = v10 + 1;
    if ( v4 > 0x1E )
    {
      *v10 = 31;
      if ( v5 >= 0x80 )
      {
        do
        {
          *v11++ = v5 | 0x80;
          v12 = v5 >> 14;
          v5 >>= 7;
        }
        while ( v12 );
        v10 = v11 - 1;
      }
      *v11 = v5;
      v11 = v10 + 2;
    }
    else
    {
      *v10 = v4;
    }
    if ( &v11[-*(_QWORD *)(a2 + 24)] != (_BYTE *)v6 )
      sub_100526C00();
    result = 0;
    *(_QWORD *)(a2 + 24) = v11;
  }
  return result;
}
