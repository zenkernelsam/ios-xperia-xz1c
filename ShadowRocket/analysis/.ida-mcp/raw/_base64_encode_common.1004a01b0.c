// _base64_encode_common @ 0x1004a01b0
__int64 __fastcall base64_encode_common(char *a1, int a2, _BYTE *a3, int a4, int a5)
{
  _BYTE *v5; // x8
  __int64 v6; // x10
  char *v7; // x11
  int v8; // w14
  unsigned int v9; // w15
  unsigned int v10; // w14
  unsigned int v11; // w15
  unsigned int v12; // w14
  unsigned int v13; // w14
  int v14; // w13
  int v15; // w11
  unsigned int v16; // w12
  unsigned int v17; // w10
  bool v18; // zf
  int v19; // w10
  unsigned __int8 v21; // [xsp+Dh] [xbp-3h]
  unsigned __int8 v22; // [xsp+Eh] [xbp-2h]
  unsigned __int8 v23; // [xsp+Fh] [xbp-1h]

  v5 = a3;
  if ( a2 >= 1 )
  {
    v6 = 0;
    v7 = &a1[a2];
    v5 = a3;
    do
    {
      *(&v21 + v6++) = *a1;
      if ( v6 == 3 )
      {
        v6 = 0;
        v8 = v21 >> 2;
        if ( a4 != 0 && v21 > 0xF7u )
          v8 += 2;
        *v5 = aAbcdefghijklmn_10[v8];
        v9 = (v22 >> 4) & 0xFFFFFFCF | (16 * (v21 & 3));
        v10 = v9 + 2;
        if ( a4 == 0 || v9 <= 0x3D )
          v10 = (v22 >> 4) & 0xFFFFFFCF | (16 * (v21 & 3));
        v5[1] = aAbcdefghijklmn_10[v10];
        v11 = (v23 >> 6) & 0xFFFFFFC3 | (4 * (v22 & 0xF));
        v12 = v11 + 2;
        if ( a4 == 0 || v11 <= 0x3D )
          v12 = (v23 >> 6) & 0xFFFFFFC3 | (4 * (v22 & 0xF));
        v5[2] = aAbcdefghijklmn_10[v12];
        v13 = v23 & 0x3F;
        v14 = v13 + 2;
        if ( a4 == 0 || v13 <= 0x3D )
          v14 = v23 & 0x3F;
        v5[3] = aAbcdefghijklmn_10[v14];
        v5 += 4;
      }
      ++a1;
    }
    while ( a1 < v7 );
    if ( v6 == 1 )
    {
      v18 = v21 <= 0xF7u || a4 == 0;
      v19 = v21 >> 2;
      if ( !v18 )
        v19 += 2;
      *v5 = aAbcdefghijklmn_10[v19];
      v5[1] = aAbcdefghijklmn_10[16 * (v21 & 3)];
      if ( !a5 )
      {
        v5 += 2;
        goto LABEL_32;
      }
      v5[2] = 61;
      goto LABEL_30;
    }
    if ( v6 == 2 )
    {
      v15 = v21 >> 2;
      if ( a4 != 0 && v21 > 0xF7u )
        v15 += 2;
      *v5 = aAbcdefghijklmn_10[v15];
      v16 = (v22 >> 4) & 0xFFFFFFCF | (16 * (v21 & 3));
      if ( a4 != 0 && v16 > 0x3D )
        v17 = v16 + 2;
      else
        v17 = (v22 >> 4) & 0xFFFFFFCF | (16 * (v21 & 3));
      v5[1] = aAbcdefghijklmn_10[v17];
      v5[2] = aAbcdefghijklmn_10[4 * (v22 & 0xF)];
      if ( !a5 )
      {
        v5 += 3;
        goto LABEL_32;
      }
LABEL_30:
      v5[3] = 61;
      v5 += 4;
    }
  }
LABEL_32:
  *v5 = 0;
  return (unsigned int)((_DWORD)v5 - (_DWORD)a3);
}
