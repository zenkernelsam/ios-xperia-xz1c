// _ip4addr_ntoa_r @ 0x10043dfb4
_BYTE *__fastcall ip4addr_ntoa_r(int *a1, _BYTE *a2, int a3)
{
  int v3; // w8
  __int64 v4; // x9
  _BYTE *v5; // x15
  int v6; // w16
  unsigned __int8 v7; // w0
  unsigned __int8 v8; // w17
  unsigned int v9; // w4
  char v10; // w5
  char v11; // w3
  __int64 v12; // x17
  int v13; // w0
  _BYTE *v14; // x16
  _BYTE v17[3]; // [xsp+9h] [xbp-7h]
  int v18; // [xsp+Ch] [xbp-4h]

  v3 = 0;
  v4 = 0;
  v18 = *a1;
  v5 = a2;
  while ( 1 )
  {
    v6 = 0;
    v7 = *((_BYTE *)&v18 + v4);
    do
    {
      v8 = v7;
      v9 = v7;
      v7 /= 0xAu;
      v10 = (v8 - 10 * v7) | 0x30;
      v11 = v6 + 1;
      v12 = (unsigned __int8)v6;
      v17[(unsigned __int8)v6++] = v10;
    }
    while ( v9 > 9 );
    *((_BYTE *)&v18 + v4) = v7;
    if ( v11 )
      break;
    v14 = v5;
LABEL_13:
    if ( v3 >= a3 )
      return 0;
    ++v3;
    *v14 = 46;
    v5 = v14 + 1;
    if ( v4++ == 3 )
    {
      *v14 = 0;
      return a2;
    }
  }
  if ( v3 <= a3 )
    v13 = a3;
  else
    v13 = v3;
  v14 = v5;
  while ( v13 != v3 )
  {
    ++v3;
    *v14++ = v17[v12];
    if ( --v12 == -1 )
      goto LABEL_13;
  }
  return 0;
}
