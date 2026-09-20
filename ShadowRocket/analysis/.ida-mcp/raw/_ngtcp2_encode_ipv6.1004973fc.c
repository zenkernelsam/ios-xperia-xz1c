// _ngtcp2_encode_ipv6 @ 0x1004973fc
_BYTE *__fastcall ngtcp2_encode_ipv6(_BYTE *result, __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v4; // x20
  unsigned __int64 v5; // x9
  __int64 v6; // x8
  unsigned __int64 v7; // x10
  unsigned __int16 *v8; // x13
  __int64 v9; // x14
  __int64 v11; // x21
  __int64 v12; // x22
  _WORD *v13; // x19
  unsigned __int64 v14; // x9
  unsigned __int64 v15; // x20
  _BYTE *v16; // x19
  _WORD v17[1]; // [xsp+8h] [xbp-48h] BYREF
  _WORD v18[7]; // [xsp+Ah] [xbp-46h] BYREF

  v2 = 0;
  do
    v17[v2] = *(_WORD *)(a2 + v2 * 2);
  while ( v2++ < 7 );
  v4 = 0;
  v5 = 0;
  v6 = 8;
  v7 = 1;
  while ( 1 )
  {
    v8 = &v18[v5];
    while ( v17[v5] )
    {
      ++v5;
      ++v8;
      if ( v5 == 8 )
        goto LABEL_19;
    }
    if ( v5 > 6 )
      break;
    v9 = 0;
    while ( !*v8++ )
    {
      ++v9;
      if ( v5 + v9 - 1 >= 6 )
      {
        v7 = v9 + 1;
        goto LABEL_17;
      }
    }
    if ( v9 + 1 > v4 )
    {
      v4 = v9 + 1;
      v6 = v5;
    }
    v5 += v9 + 1;
  }
LABEL_17:
  if ( v7 > v4 )
  {
    v4 = v7;
    v6 = v5;
  }
LABEL_19:
  if ( v4 == 1 )
    v11 = 8;
  else
    v11 = v6;
  if ( !v11 )
    goto LABEL_27;
  result = (_BYTE *)sub_1004975B4(result, v17);
  v12 = v11 - 1;
  if ( v11 == 1 )
    goto LABEL_27;
  v13 = v18;
  do
  {
    *result = 58;
    result = (_BYTE *)sub_1004975B4(result + 1, v13++);
    --v12;
  }
  while ( v12 );
  if ( v11 != 8 )
  {
LABEL_27:
    *result = 58;
    v14 = v11 + v4;
    if ( v11 + v4 == 8 )
    {
      result[1] = 58;
      result += 2;
    }
    else if ( v14 > 7 )
    {
      ++result;
    }
    else
    {
      v15 = 8 - v14;
      v16 = &v17[v14];
      ++result;
      do
      {
        *result = 58;
        result = (_BYTE *)sub_1004975B4(result + 1, v16);
        v16 += 2;
        --v15;
      }
      while ( v15 );
    }
  }
  return result;
}
