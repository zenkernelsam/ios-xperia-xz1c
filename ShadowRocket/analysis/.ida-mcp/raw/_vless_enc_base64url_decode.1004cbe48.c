// _vless_enc_base64url_decode @ 0x1004cbe48
__int64 __fastcall vless_enc_base64url_decode(unsigned __int8 *a1, __int64 a2, __int64 a3, _QWORD *a4)
{
  unsigned __int64 v4; // x8
  int v6; // w11
  unsigned int v7; // w9
  __int64 v8; // x8
  int v9; // t1
  int v10; // w12

  v4 = a2 & 3;
  if ( v4 > 1 )
  {
    if ( v4 != 2 )
      v4 = 1;
  }
  else if ( (a2 & 3) != 0 )
  {
    return 0xFFFFFFFFLL;
  }
  if ( *a4 < 3 * ((v4 + a2) >> 2) - v4 )
    return 0xFFFFFFFFLL;
  if ( a2 )
  {
    v6 = 0;
    v7 = 0;
    v8 = 0;
    while ( 1 )
    {
      v9 = *a1++;
      v10 = byte_100673B44[v9];
      if ( v10 < 0 )
        return 0xFFFFFFFFLL;
      v7 = v10 | (v7 << 6);
      if ( v6 < 2 )
      {
        v6 += 6;
      }
      else
      {
        *(_BYTE *)(a3 + v8++) = v7 >> (v6 - 2);
        v6 -= 2;
      }
      if ( !--a2 )
        goto LABEL_17;
    }
  }
  v8 = 0;
LABEL_17:
  *a4 = v8;
  return 0;
}
