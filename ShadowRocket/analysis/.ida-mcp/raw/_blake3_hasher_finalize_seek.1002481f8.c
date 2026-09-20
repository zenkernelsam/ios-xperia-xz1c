// _blake3_hasher_finalize_seek @ 0x1002481f8
unsigned __int8 *__fastcall blake3_hasher_finalize_seek(
        unsigned __int8 *result,
        unsigned __int64 a2,
        char *a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int128 a13,
        __int128 a14,
        __int64 a15,
        __int128 a16,
        __int128 a17,
        __int128 a18,
        __int128 a19,
        unsigned __int8 a20,
        unsigned __int8 a21,
        __int128 a22,
        __int128 a23)
{
  unsigned __int64 v23; // x20
  unsigned __int8 *v26; // x22
  __int64 v27; // x23
  __int64 v28; // x8
  __int64 v29; // x9
  unsigned __int8 v30; // w10
  __int64 v31; // x3
  __int128 v32; // q1
  unsigned __int8 v33; // w8
  bool v34; // w9
  unsigned __int8 v35; // w2
  __int64 v36; // x10
  __int128 v37; // q1
  unsigned __int64 v38; // x22
  unsigned __int64 v39; // x23
  size_t v40; // x21
  size_t v41; // x23
  unsigned __int64 v42; // x20
  unsigned __int8 v43; // w8
  __int128 v44; // q1
  unsigned __int8 *v45; // x10
  __int64 v46; // x25
  __int128 v47; // q1
  unsigned __int8 v48; // w8
  unsigned __int64 v49; // x22
  unsigned __int64 v50; // x23
  size_t v51; // x21
  __int128 v52; // [xsp+0h] [xbp-120h]
  __int128 v53; // [xsp+10h] [xbp-110h]
  __int128 v54; // [xsp+20h] [xbp-100h] BYREF
  __int128 v55; // [xsp+30h] [xbp-F0h]
  __int64 v56; // [xsp+40h] [xbp-E0h]
  __int128 v57; // [xsp+48h] [xbp-D8h] BYREF
  __int128 v58; // [xsp+58h] [xbp-C8h]
  __int128 v59; // [xsp+68h] [xbp-B8h]
  __int128 v60; // [xsp+78h] [xbp-A8h]
  unsigned __int8 v61; // [xsp+88h] [xbp-98h]
  unsigned __int8 v62; // [xsp+89h] [xbp-97h]
  __int128 __src; // [xsp+90h] [xbp-90h] BYREF
  __int128 v64; // [xsp+A0h] [xbp-80h]

  if ( !a4 )
    return result;
  v23 = a4;
  v26 = result;
  v27 = result[144];
  if ( result[144] )
  {
    v28 = result[137];
    v29 = result[136];
    if ( v29 | (v28 << 6) )
    {
      v30 = result[138];
      v31 = *((_QWORD *)result + 8);
      v32 = *((_OWORD *)result + 3);
      v54 = *((_OWORD *)result + 2);
      v55 = v32;
      v57 = *(_OWORD *)(result + 72);
      v58 = *(_OWORD *)(result + 88);
      v59 = *(_OWORD *)(result + 104);
      v60 = *(_OWORD *)(result + 120);
      v56 = v31;
      v61 = v29;
      v62 = v30 | ((_DWORD)v28 == 0) | 2;
    }
    else
    {
      v43 = result[138] | 4;
      v44 = *((_OWORD *)result + 1);
      v54 = *(_OWORD *)result;
      v55 = v44;
      v56 = 0;
      v61 = 64;
      v62 = v43;
      v27 -= 2;
      v45 = &result[32 * v27];
      v57 = *(_OWORD *)(v45 + 145);
      v58 = *(_OWORD *)(v45 + 161);
      v59 = *(_OWORD *)(v45 + 177);
      v60 = *(_OWORD *)(v45 + 193);
      if ( !v27 )
        goto LABEL_17;
    }
    v46 = 32 * v27 + 113;
    do
    {
      --v27;
      v52 = *(_OWORD *)&v26[v46];
      v53 = *(_OWORD *)&v26[v46 + 16];
      __src = v54;
      v64 = v55;
      result = (unsigned __int8 *)blake3_compress_in_place();
      v59 = v54;
      *(_QWORD *)&v60 = v55;
      *(_WORD *)((char *)&v60 + 9) = DWORD2(v55) >> 8;
      v47 = *((_OWORD *)v26 + 1);
      v54 = *(_OWORD *)v26;
      v55 = v47;
      v57 = v52;
      BYTE8(v60) = BYTE8(v64);
      BYTE11(v60) = BYTE11(v64);
      HIDWORD(v60) = HIDWORD(v64);
      v48 = v26[138] | 4;
      v56 = 0;
      v58 = v53;
      v61 = 64;
      v46 -= 32;
      v62 = v48;
    }
    while ( v27 );
LABEL_17:
    v49 = a2 >> 6;
    v50 = a2 & 0x3F;
    if ( (a2 & 0x3F) != 0 )
    {
      blake3_compress_xof();
      if ( 64 - v50 >= v23 )
        v51 = v23;
      else
        v51 = 64 - v50;
      result = (unsigned __int8 *)memcpy(a3, (char *)&__src + v50, v51);
      a3 += v51;
      v23 -= v51;
      ++v49;
    }
    if ( v23 >= 0x40 )
      result = (unsigned __int8 *)blake3_xof_many((__int64)&v54, (int *)&v57, v61, v49, v62 | 8u, (__int64)a3, v23 >> 6);
    v41 = v23 & 0x3F;
    if ( (v23 & 0x3F) != 0 )
    {
      v42 = v23 & 0xFFFFFFFFFFFFFFC0LL;
      goto LABEL_26;
    }
    return result;
  }
  v33 = result[138];
  v34 = result[137] == 0;
  v35 = result[136];
  v36 = *((_QWORD *)result + 8);
  v37 = *((_OWORD *)result + 3);
  v54 = *((_OWORD *)result + 2);
  v55 = v37;
  v57 = *(_OWORD *)(result + 72);
  v58 = *(_OWORD *)(result + 88);
  v59 = *(_OWORD *)(result + 104);
  v60 = *(_OWORD *)(result + 120);
  v61 = v35;
  v56 = v36;
  v38 = a2 >> 6;
  v62 = v33 | v34 | 2;
  v39 = a2 & 0x3F;
  if ( (a2 & 0x3F) != 0 )
  {
    blake3_compress_xof();
    if ( 64 - v39 >= v23 )
      v40 = v23;
    else
      v40 = 64 - v39;
    result = (unsigned __int8 *)memcpy(a3, (char *)&__src + v39, v40);
    a3 += v40;
    v23 -= v40;
    ++v38;
  }
  if ( v23 >= 0x40 )
    result = (unsigned __int8 *)blake3_xof_many((__int64)&v54, (int *)&v57, v61, v38, v62 | 8u, (__int64)a3, v23 >> 6);
  v41 = v23 & 0x3F;
  if ( (v23 & 0x3F) != 0 )
  {
    v42 = v23 & 0xFFFFFFFFFFFFFFC0LL;
LABEL_26:
    blake3_compress_xof();
    return (unsigned __int8 *)memcpy(&a3[v42], &__src, v41);
  }
  return result;
}
