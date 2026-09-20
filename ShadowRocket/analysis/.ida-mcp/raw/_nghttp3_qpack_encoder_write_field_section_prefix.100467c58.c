// _nghttp3_qpack_encoder_write_field_section_prefix @ 0x100467c58
__int64 __fastcall nghttp3_qpack_encoder_write_field_section_prefix(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x20
  unsigned __int64 v6; // x8
  unsigned __int64 v7; // x24
  _BOOL4 v8; // w22
  unsigned __int64 v9; // x9
  __int64 v10; // x8
  int v11; // w25
  unsigned __int64 v12; // x10
  unsigned __int64 v13; // x23
  __int64 v14; // x9
  unsigned __int64 v15; // x10
  unsigned __int64 v16; // x11
  _BYTE *v17; // x21
  __int64 result; // x0
  _BYTE *v19; // x9
  _BYTE *v20; // x8
  unsigned __int64 v21; // x10
  unsigned __int64 v22; // x9
  char v23; // w10
  _BYTE *v24; // x9
  unsigned __int64 v25; // x8

  v4 = a4;
  if ( a3 )
  {
    v6 = a3 % ((*(_QWORD *)(a1 + 72) >> 4) & 0xFFFFFFFFFFFFFFEuLL);
    v7 = v6 + 1;
    v8 = a4 < a3;
    if ( a4 >= a3 )
      v4 = a4 - a3;
    else
      v4 = ~a4 + a3;
    v9 = v6 - 254;
    if ( v6 >= 0xFE )
    {
      if ( v9 < 0x80 )
      {
        v11 = 0;
        v10 = 2;
      }
      else
      {
        v10 = 2;
        do
        {
          v12 = v9 >> 14;
          v9 >>= 7;
          ++v10;
        }
        while ( v12 );
        v11 = 0;
      }
    }
    else
    {
      v10 = 1;
      v11 = 1;
    }
  }
  else
  {
    v8 = 0;
    v7 = 0;
    v11 = 1;
    v10 = 1;
  }
  v13 = v4 - 127;
  if ( v4 >= 0x7F )
  {
    v14 = 2;
    if ( v13 >= 0x80 )
    {
      v15 = v4 - 127;
      do
      {
        v16 = v15 >> 14;
        v15 >>= 7;
        ++v14;
      }
      while ( v16 );
    }
  }
  else
  {
    v14 = 1;
  }
  v17 = (_BYTE *)(v14 + v10);
  result = sub_100469B74(a2, v14 + v10, *(_QWORD *)(a1 + 48));
  if ( !(_DWORD)result )
  {
    v19 = *(_BYTE **)(a2 + 24);
    v20 = v19 + 1;
    if ( v11 )
    {
      *v19 = v7;
    }
    else
    {
      *v19 = -1;
      v21 = v7 - 255;
      if ( v7 - 255 >= 0x80 )
      {
        do
        {
          *v20++ = v21 | 0x80;
          v22 = v21 >> 14;
          v21 >>= 7;
        }
        while ( v22 );
        v19 = v20 - 1;
      }
      *v20 = v21;
      v20 = v19 + 2;
    }
    if ( v8 )
      v23 = 0x80;
    else
      v23 = 0;
    v24 = v20 + 1;
    if ( v4 > 0x7E )
    {
      *v20 = v23 | 0x7F;
      if ( v13 >= 0x80 )
      {
        do
        {
          *v24++ = v13 | 0x80;
          v25 = v13 >> 14;
          v13 >>= 7;
        }
        while ( v25 );
        v20 = v24 - 1;
      }
      *v24 = v13;
      v24 = v20 + 2;
    }
    else
    {
      *v20 = v23 | v4;
    }
    if ( &v24[-*(_QWORD *)(a2 + 24)] != v17 )
      sub_100526B88();
    result = 0;
    *(_QWORD *)(a2 + 24) = v24;
  }
  return result;
}
