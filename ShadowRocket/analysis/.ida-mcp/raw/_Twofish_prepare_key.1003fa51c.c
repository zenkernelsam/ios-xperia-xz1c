// _Twofish_prepare_key @ 0x1003fa51c
__int64 __fastcall Twofish_prepare_key(__int64 a1, unsigned int a2, _DWORD *a3)
{
  unsigned __int64 v6; // x21
  unsigned int v7; // w8
  __int64 v8; // x20
  _DWORD *v9; // x24
  int v10; // w22
  int v11; // w8
  unsigned __int64 v12; // t2
  bool v13; // cf
  __int64 v14; // x8
  __int64 v15; // x9
  char *v16; // x11
  _BYTE *v17; // x12
  __int64 v18; // t1
  unsigned int v19; // w1
  char v20; // w17
  __int64 v21; // x16
  unsigned __int64 i; // x0
  int v23; // w2
  int v24; // w3
  _BYTE *v25; // x4
  unsigned __int8 v26; // w5
  char v27; // w8
  char v28; // w9
  char v29; // w10
  char v30; // w11
  char v31; // w12
  char v32; // w13
  char v33; // w14
  char v34; // w15
  char v35; // w16
  char v36; // w17
  char v37; // w0
  char v38; // w1
  char v39; // w2
  char *v40; // x3
  __int64 v41; // x4
  char v42; // w5
  char v43; // w6
  char v44; // w21
  char v45; // t1
  char v46; // w8
  char v47; // w9
  char v48; // w10
  char v49; // w11
  char v50; // w12
  char v51; // w13
  char v52; // w14
  char v53; // w15
  char v54; // w16
  _BYTE *v55; // x17
  __int64 v56; // x0
  char v57; // w1
  char v58; // w2
  char v59; // w5
  char v60; // w8
  char v61; // w9
  char v62; // w10
  char v63; // w11
  char v64; // w12
  char *v65; // x13
  __int64 v66; // x14
  char v67; // w15
  char v68; // w16
  char v69; // w1
  char v70; // t1
  _BYTE v71[4]; // [xsp+4h] [xbp-7Ch] BYREF
  __int64 v72; // [xsp+8h] [xbp-78h] BYREF
  char v73; // [xsp+24h] [xbp-5Ch] BYREF
  char v74; // [xsp+25h] [xbp-5Bh]
  char v75; // [xsp+26h] [xbp-5Ah]
  char v76; // [xsp+27h] [xbp-59h]
  char v77; // [xsp+2Bh] [xbp-55h]
  char v78; // [xsp+2Ch] [xbp-54h]
  char v79; // [xsp+2Dh] [xbp-53h]
  char v80; // [xsp+2Eh] [xbp-52h]
  char v81; // [xsp+2Fh] [xbp-51h]
  char v82; // [xsp+34h] [xbp-4Ch]
  char v83; // [xsp+35h] [xbp-4Bh]
  char v84; // [xsp+36h] [xbp-4Ah]
  char v85; // [xsp+37h] [xbp-49h]
  char v86; // [xsp+3Ch] [xbp-44h]
  char v87; // [xsp+3Dh] [xbp-43h]
  char v88; // [xsp+3Eh] [xbp-42h]
  char v89; // [xsp+3Fh] [xbp-41h]

  if ( (byte_1008032B8 & 1) == 0 )
  {
    while ( 1 )
      ;
  }
  if ( a2 > 0x20 )
    return 4294967281LL;
  __memcpy_chk(v71, a1, a2, 68);
  bzero(&v71[a2], 68LL - a2);
  v6 = 0;
  v7 = (a2 + 7) >> 3;
  if ( v7 <= 2 )
    v8 = 2;
  else
    v8 = v7;
  v9 = a3 + 1025;
  do
  {
    v10 = sub_1003FAA40(v6, v71, v8);
    HIDWORD(v12) = sub_1003FAA40((unsigned int)v6 | 1, &v72, v8);
    LODWORD(v12) = HIDWORD(v12);
    v11 = v12 >> 24;
    HIDWORD(v12) = v11 + v10 + v11;
    LODWORD(v12) = HIDWORD(v12);
    *(v9 - 1) = v11 + v10;
    *v9 = v12 >> 23;
    v9 += 2;
    v13 = v6 >= 0x26;
    v6 += 2LL;
  }
  while ( !v13 );
  v14 = 0;
  v15 = 0;
  v16 = &v73;
  v17 = &v71[(unsigned int)(8 * v8)];
  do
  {
    *(_DWORD *)v16 = 0;
    v18 = *((_QWORD *)v17 - 1);
    v17 -= 8;
    *(_QWORD *)(v16 + 4) = v18;
    v19 = (unsigned __int8)v16[11];
    v20 = *(&v78 + 8 * v15);
    v21 = v14;
    for ( i = 12; i > 4; --i )
    {
      v23 = dword_100659C1C[v19 >> 7] ^ (2 * v19);
      v24 = dword_100659C24[v19 & 1] ^ (v19 >> 1) ^ v23;
      v25 = &v71[v21];
      v26 = *(&v80 + v21) ^ v24;
      LOBYTE(v24) = v20 ^ v24;
      v20 = *(&v77 + v21) ^ v19;
      v19 = v26;
      v25[42] = v26;
      v25[41] = *(&v79 + v21) ^ v23;
      v25[40] = v24;
      v25[39] = v20;
      --v21;
    }
    v16 += 8;
    ++v15;
    v14 += 8;
  }
  while ( v17 > v71 );
  switch ( (_DWORD)v8 )
  {
    case 2:
      v60 = v78;
      v61 = v73;
      v62 = v79;
      v63 = v74;
      v64 = v80;
      v65 = byte_1008033B9;
      v66 = 256;
      v67 = v75;
      v68 = v81;
      v69 = v76;
      do
      {
        *a3 = dword_1008034BC[(unsigned __int8)(v61 ^ byte_1008032B9[(unsigned __int8)(v60 ^ *(v65 - 256))])];
        a3[256] = dword_1008034BC[(unsigned __int8)(v63 ^ byte_1008032B9[(unsigned __int8)(v62 ^ *v65)]) + 256];
        a3[512] = dword_1008034BC[(unsigned __int8)(v67 ^ byte_1008033B9[(unsigned __int8)(v64 ^ *(v65 - 256))]) + 512];
        v70 = *v65++;
        a3[768] = dword_1008034BC[(unsigned __int8)(v69 ^ byte_1008033B9[(unsigned __int8)(v68 ^ v70)]) + 768];
        ++a3;
        --v66;
      }
      while ( v66 );
      break;
    case 3:
      v46 = v82;
      v47 = v78;
      v48 = v73;
      v49 = v83;
      v50 = v79;
      v51 = v74;
      v52 = v84;
      v53 = v80;
      v54 = v75;
      v55 = byte_1008033B9;
      v56 = 256;
      v57 = v85;
      v58 = v81;
      v59 = v76;
      do
      {
        *a3 = dword_1008034BC[(unsigned __int8)(v48
                                              ^ byte_1008032B9[(unsigned __int8)(v47
                                                                               ^ byte_1008032B9[(unsigned __int8)(v46 ^ *v55)])])];
        a3[256] = dword_1008034BC[(unsigned __int8)(v51
                                                  ^ byte_1008032B9[(unsigned __int8)(v50
                                                                                   ^ byte_1008033B9[(unsigned __int8)(v49 ^ *v55)])])
                                + 256];
        a3[512] = dword_1008034BC[(unsigned __int8)(v54
                                                  ^ byte_1008033B9[(unsigned __int8)(v53
                                                                                   ^ byte_1008032B9[(unsigned __int8)(v52 ^ *(v55 - 256))])])
                                + 512];
        a3[768] = dword_1008034BC[(unsigned __int8)(v59
                                                  ^ byte_1008033B9[(unsigned __int8)(v58
                                                                                   ^ byte_1008033B9[(unsigned __int8)(v57 ^ *(v55 - 256))])])
                                + 768];
        ++a3;
        ++v55;
        --v56;
      }
      while ( v56 );
      break;
    case 4:
      v27 = v86;
      v28 = v82;
      v29 = v78;
      v30 = v73;
      v31 = v87;
      v32 = v83;
      v33 = v79;
      v34 = v74;
      v35 = v88;
      v36 = v84;
      v37 = v80;
      v38 = v75;
      v39 = v89;
      v40 = byte_1008033B9;
      v41 = 256;
      v42 = v85;
      v43 = v81;
      v44 = v76;
      do
      {
        *a3 = dword_1008034BC[(unsigned __int8)(v30
                                              ^ byte_1008032B9[(unsigned __int8)(v29
                                                                               ^ byte_1008032B9[(unsigned __int8)(v28 ^ byte_1008033B9[(unsigned __int8)(v27 ^ *v40)])])])];
        a3[256] = dword_1008034BC[(unsigned __int8)(v34
                                                  ^ byte_1008032B9[(unsigned __int8)(v33
                                                                                   ^ byte_1008033B9[(unsigned __int8)(v32 ^ byte_1008033B9[(unsigned __int8)(v31 ^ *(v40 - 256))])])])
                                + 256];
        a3[512] = dword_1008034BC[(unsigned __int8)(v38
                                                  ^ byte_1008033B9[(unsigned __int8)(v37
                                                                                   ^ byte_1008032B9[(unsigned __int8)(v36 ^ byte_1008032B9[(unsigned __int8)(v35 ^ *(v40 - 256))])])])
                                + 512];
        v45 = *v40++;
        a3[768] = dword_1008034BC[(unsigned __int8)(v44
                                                  ^ byte_1008033B9[(unsigned __int8)(v43
                                                                                   ^ byte_1008033B9[(unsigned __int8)(v42 ^ byte_1008032B9[(unsigned __int8)(v39 ^ v45)])])])
                                + 768];
        ++a3;
        --v41;
      }
      while ( v41 );
      break;
  }
  return 1;
}
