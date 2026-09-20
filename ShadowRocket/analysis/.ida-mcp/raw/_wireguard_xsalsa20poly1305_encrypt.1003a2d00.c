// _wireguard_xsalsa20poly1305_encrypt @ 0x1003a2d00
__int64 __fastcall wireguard_xsalsa20poly1305_encrypt(
        __int64 a1,
        char *a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5)
{
  __int64 v9; // x8
  char *v10; // x9
  char *v11; // x10
  _BYTE *v12; // x11
  __int64 v13; // x12
  char v14; // w13
  char v15; // t1
  char v16; // t1
  unsigned __int64 v17; // x23
  char *v18; // x22
  __int64 v19; // x24
  __int64 v20; // x25
  __int64 v21; // x9
  __int64 v22; // x8
  _BYTE v24[64]; // [xsp+0h] [xbp-160h] BYREF
  _OWORD v25[2]; // [xsp+40h] [xbp-120h] BYREF
  _OWORD v26[2]; // [xsp+60h] [xbp-100h] BYREF
  __int64 v27; // [xsp+80h] [xbp-E0h] BYREF
  int v28; // [xsp+A0h] [xbp-C0h] BYREF
  __int128 v29; // [xsp+A4h] [xbp-BCh]
  int v30; // [xsp+B4h] [xbp-ACh]
  __int64 v31; // [xsp+B8h] [xbp-A8h]
  __int64 v32; // [xsp+C0h] [xbp-A0h]
  int v33; // [xsp+C8h] [xbp-98h]
  __int128 v34; // [xsp+CCh] [xbp-94h]
  int v35; // [xsp+DCh] [xbp-84h]
  _OWORD v36[2]; // [xsp+E0h] [xbp-80h] BYREF

  sub_1003A2ACC(v36, a4, a5);
  v29 = v36[0];
  v31 = *(_QWORD *)(a4 + 16);
  v28 = 1634760805;
  v30 = 857760878;
  v32 = 0;
  v34 = v36[1];
  v33 = 2036477234;
  v35 = 1797285236;
  sub_1003A2EA8(v26, &v28);
  v25[0] = v26[0];
  v25[1] = v26[1];
  v9 = 32;
  if ( a3 < 0x20 )
    v9 = a3;
  if ( a3 )
  {
    v10 = (char *)&v27;
    v11 = a2;
    v12 = (_BYTE *)(a1 + 16);
    v13 = v9;
    do
    {
      v15 = *v11++;
      v14 = v15;
      v16 = *v10++;
      *v12++ = v16 ^ v14;
      --v13;
    }
    while ( v13 );
  }
  v17 = a3 - v9;
  if ( a3 != v9 )
  {
    v18 = &a2[v9];
    v19 = a1 + 16 + v9;
    v20 = 1;
    do
    {
      v32 = v20;
      sub_1003A2EA8(v24, &v28);
      v21 = 0;
      if ( v17 >= 0x40 )
        v22 = 64;
      else
        v22 = v17;
      do
      {
        *(_BYTE *)(v19 + v21) = v24[v21] ^ v18[v21];
        ++v21;
      }
      while ( v22 != v21 );
      v19 += v22;
      v18 += v22;
      ++v20;
      v17 -= v22;
    }
    while ( v17 );
  }
  return sub_1003A30C8(a1, a1 + 16, a3, v25);
}
