// _ssh_poly1305_auth @ 0x100401820
__int64 __fastcall ssh_poly1305_auth(
        __int64 a1,
        unsigned int *a2,
        unsigned __int64 a3,
        unsigned __int16 *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        unsigned int a14,
        unsigned int a15,
        unsigned __int16 a16,
        unsigned __int8 a17,
        unsigned __int8 a18,
        unsigned int a19)
{
  int v20; // w22
  int v21; // w16
  int v22; // w23
  int v23; // w24
  unsigned int v24; // w25
  unsigned int v25; // w8
  int v26; // w13
  unsigned int v27; // w12
  __int64 v28; // x20
  __int64 v29; // x7
  unsigned __int64 v30; // x5
  unsigned __int64 v31; // x0
  unsigned int v32; // w26
  unsigned int v33; // w28
  unsigned int v34; // w27
  __int64 v35; // x6
  unsigned int v36; // w19
  __int64 v37; // x9
  __int64 v38; // x10
  unsigned __int64 v39; // x11
  unsigned __int64 v40; // x12
  __int64 v41; // x13
  unsigned int v42; // w8
  unsigned int v43; // w9
  unsigned int v44; // w10
  unsigned int v45; // w12
  unsigned int i; // w11
  unsigned __int64 v47; // x13
  int v48; // w17
  unsigned __int64 v49; // x13
  unsigned __int64 v50; // x13
  unsigned __int64 v51; // x13
  unsigned __int64 v52; // x8
  __int64 j; // x8
  int v54; // w24
  unsigned __int64 v55; // x19
  __int64 v56; // x23
  __int64 v57; // x22
  __int64 v58; // x20
  unsigned __int64 v59; // x11
  unsigned int v60; // w9
  int v61; // w10
  unsigned int v62; // w9
  int v63; // w11
  unsigned int v64; // w9
  int v65; // w12
  unsigned int v66; // w9
  unsigned int v67; // w8
  int v68; // w13
  unsigned int v69; // w8
  unsigned int v70; // w15
  unsigned int v71; // w16
  unsigned int v72; // w17
  int v73; // w14
  __int64 result; // x0
  unsigned int v75; // w1
  unsigned int v76; // w8
  unsigned int v77; // w11
  unsigned int v78; // w12
  unsigned __int64 v79; // x10
  unsigned __int64 v80; // x8
  unsigned __int64 v81; // x11
  unsigned __int64 v82; // x9
  unsigned __int64 v83; // x8
  unsigned __int64 v84; // x8
  unsigned __int64 v85; // x8
  int v88; // [xsp+14h] [xbp-7Ch]
  int v89; // [xsp+1Ch] [xbp-74h]
  int v90; // [xsp+20h] [xbp-70h]
  int v91; // [xsp+24h] [xbp-6Ch]
  unsigned int v92; // [xsp+28h] [xbp-68h] BYREF
  unsigned int v93; // [xsp+2Ch] [xbp-64h]
  unsigned __int16 v94; // [xsp+30h] [xbp-60h]
  unsigned __int8 v95; // [xsp+32h] [xbp-5Eh]
  unsigned __int8 v96; // [xsp+33h] [xbp-5Dh]
  unsigned int v97; // [xsp+34h] [xbp-5Ch]

  v20 = 0;
  v21 = 0;
  v22 = 0;
  v23 = 0;
  v24 = 0;
  v25 = *((unsigned __int8 *)a4 + 3);
  v26 = (*((unsigned __int8 *)a4 + 11) << 24)
      | (*((unsigned __int8 *)a4 + 10) << 16)
      | (*((unsigned __int8 *)a4 + 9) << 8);
  v27 = *((unsigned __int8 *)a4 + 12);
  v28 = (*a4 | (*((unsigned __int8 *)a4 + 2) << 16)) & 0xFCFFFFFF | ((v25 & 3) << 24);
  v29 = ((v25 >> 2) | ((a4[2] | (*((unsigned __int8 *)a4 + 6) << 16)) << 6)) & 0x3FFFF03;
  v30 = (__PAIR64__(
           *((unsigned __int8 *)a4 + 8) | (*((unsigned __int8 *)a4 + 9) << 8),
           (*((unsigned __int8 *)a4 + 6) << 16) | (*((unsigned __int8 *)a4 + 7) << 24)) >> 20)
      & 0x3FFC0FF;
  v31 = (__PAIR64__(v27, v26) >> 14) & 0x3F03FFF;
  v32 = (unsigned __int16)(*((unsigned __int8 *)a4 + 14) << 8)
      | ((*((_BYTE *)a4 + 15) & 0xF) << 16)
      | *((unsigned __int8 *)a4 + 13);
  v33 = 5 * v29;
  v34 = 5 * v30;
  v35 = (unsigned int)(5 * v31);
  v36 = 5 * v32;
  v88 = (__PAIR64__(v27, v26) >> 14) & 0x3F03FFF;
  if ( a3 < 0x10 )
    goto LABEL_4;
LABEL_2:
  v37 = *a2;
  v38 = a2[1];
  v39 = *((unsigned __int16 *)a2 + 4) | ((unsigned __int64)*((unsigned __int8 *)a2 + 10) << 16);
  v40 = v39 | ((unsigned __int64)*((unsigned __int8 *)a2 + 11) << 24);
  v41 = a2[3];
  a2 += 4;
  a3 -= 16LL;
  v42 = (v37 & 0x3FFFFFF) + v24;
  v43 = (((v37 | (unsigned __int64)(v38 << 32)) >> 26) & 0x3FFFFFF) + v23;
  v44 = (((v38 | (v39 << 32)) >> 20) & 0x3FFFFFF) + v22;
  v45 = (((v40 | (v41 << 32)) >> 14) & 0x3FFFFFF) + v21;
  for ( i = v20 + ((unsigned int)v41 >> 8) + 0x1000000; ; i = v20 + (v97 >> 8) )
  {
    v47 = v45 * (unsigned __int64)v34
        + i * (unsigned __int64)v33
        + v44 * (unsigned __int64)(unsigned int)v35
        + v43 * (unsigned __int64)v36
        + v42 * (unsigned __int64)(unsigned int)v28;
    v48 = v47 & 0x3FFFFFF;
    v49 = v45 * (unsigned __int64)(unsigned int)v35
        + i * (unsigned __int64)v34
        + v44 * (unsigned __int64)v36
        + v43 * (unsigned __int64)(unsigned int)v28
        + v42 * (unsigned __int64)(unsigned int)v29
        + (v47 >> 26);
    v23 = v49 & 0x3FFFFFF;
    v50 = v45 * (unsigned __int64)v36
        + i * (unsigned __int64)(unsigned int)v35
        + v44 * (unsigned __int64)(unsigned int)v28
        + v43 * (unsigned __int64)(unsigned int)v29
        + v42 * (unsigned __int64)(unsigned int)v30
        + (unsigned int)(v49 >> 26);
    v22 = v50 & 0x3FFFFFF;
    v51 = v45 * (unsigned __int64)(unsigned int)v28
        + i * (unsigned __int64)v36
        + v44 * (unsigned __int64)(unsigned int)v29
        + v43 * (unsigned __int64)(unsigned int)v30
        + v42 * (unsigned __int64)(unsigned int)v31
        + (unsigned int)(v50 >> 26);
    v21 = v51 & 0x3FFFFFF;
    v52 = v45 * (unsigned __int64)(unsigned int)v29
        + i * (unsigned __int64)(unsigned int)v28
        + v44 * (unsigned __int64)(unsigned int)v30
        + v43 * (unsigned __int64)(unsigned int)v31
        + v42 * (unsigned __int64)v32
        + (unsigned int)(v51 >> 26);
    v20 = v52 & 0x3FFFFFF;
    v24 = 5 * (v52 >> 26) + v48;
    if ( a3 > 0xF )
      goto LABEL_2;
LABEL_4:
    if ( !a3 )
      break;
    for ( j = 0; j != a3; ++j )
      *((_BYTE *)&v92 + j) = *((_BYTE *)a2 + j);
    *((_BYTE *)&v92 + a3) = 1;
    if ( (unsigned __int64)(j - 1) <= 0xD )
    {
      v89 = v23;
      v90 = v22;
      v54 = v21;
      v55 = v30;
      v56 = v35;
      v91 = v20;
      v57 = v28;
      v58 = v29;
      bzero((char *)&v92 + j + 1, a3 ^ 0xF);
      v29 = v58;
      v28 = v57;
      v35 = v56;
      v22 = v90;
      v20 = v91;
      v30 = v55;
      v21 = v54;
      v36 = 5 * v32;
      v23 = v89;
      LODWORD(v31) = v88;
    }
    a3 = 0;
    v59 = v94 | ((unsigned __int64)v95 << 16);
    v42 = (v92 & 0x3FFFFFF) + v24;
    v43 = (((v92 | ((unsigned __int64)v93 << 32)) >> 26) & 0x3FFFFFF) + v23;
    v44 = (((v93 | (v59 << 32)) >> 20) & 0x3FFFFFF) + v22;
    v45 = (((v59 | ((unsigned __int64)v96 << 24) | ((unsigned __int64)v97 << 32)) >> 14) & 0x3FFFFFF) + v21;
  }
  v60 = v23 + (v24 >> 26);
  v61 = v60 & 0x3FFFFFF;
  v62 = v22 + (v60 >> 26);
  v63 = v62 & 0x3FFFFFF;
  v64 = v21 + (v62 >> 26);
  v65 = v64 & 0x3FFFFFF;
  v66 = v20 + (v64 >> 26);
  v67 = 5 * (v66 >> 26) + (v24 & 0x3FFFFFF);
  v68 = v67 & 0x3FFFFFF;
  v69 = v61 + (v67 >> 26);
  v70 = v69 + ((unsigned int)(v68 + 5) >> 26);
  v71 = v63 + (v70 >> 26);
  v72 = v65 + (v71 >> 26);
  v73 = (v66 & 0x3FFFFFF) + (v72 >> 26);
  result = (unsigned int)(v73 - 0x4000000);
  v75 = ((unsigned int)result >> 31) - 1;
  v76 = v69 & ((int)result >> 31) | v75 & 0x3FFFFFF & v70;
  v77 = v63 & ((int)result >> 31) | v75 & 0x3FFFFFF & v71;
  v78 = v65 & ((int)result >> 31) | v75 & 0x3FFFFFF & v72;
  v79 = *((unsigned int *)a4 + 4)
      + (unsigned __int64)(v75 & 0x3FFFFFF & (v68 + 5) | v68 & ((int)result >> 31) | (v76 << 26));
  v80 = *((unsigned int *)a4 + 5) + (unsigned __int64)((v76 >> 6) | (v77 << 20));
  v81 = *((unsigned int *)a4 + 6) + (unsigned __int64)((v77 >> 12) | (v78 << 14));
  v82 = *((unsigned int *)a4 + 7) + (unsigned __int64)((v78 >> 18) | ((v75 & v73 | v66 & ((int)result >> 31)) << 8));
  *(_WORD *)a1 = v79;
  *(_BYTE *)(a1 + 2) = BYTE2(v79);
  *(_BYTE *)(a1 + 3) = BYTE3(v79);
  v83 = v80 + HIDWORD(v79);
  *(_WORD *)(a1 + 4) = v83;
  *(_BYTE *)(a1 + 6) = BYTE2(v83);
  *(_BYTE *)(a1 + 7) = BYTE3(v83);
  v84 = v81 + HIDWORD(v83);
  *(_WORD *)(a1 + 8) = v84;
  *(_BYTE *)(a1 + 10) = BYTE2(v84);
  *(_BYTE *)(a1 + 11) = BYTE3(v84);
  v85 = v82 + HIDWORD(v84);
  *(_WORD *)(a1 + 12) = v85;
  *(_BYTE *)(a1 + 14) = BYTE2(v85);
  *(_BYTE *)(a1 + 15) = BYTE3(v85);
  return result;
}
