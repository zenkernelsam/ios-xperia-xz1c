// _ZSTD_encodeSequences @ 0x1004df4d4
__int64 __fastcall ZSTD_encodeSequences(
        unsigned __int64 *a1,
        unsigned __int64 a2,
        unsigned __int16 *a3,
        __int64 a4,
        unsigned __int16 *a5,
        __int64 a6,
        unsigned __int16 *a7,
        __int64 a8,
        __int64 a9,
        unsigned __int64 a10,
        int a11)
{
  unsigned __int64 v12; // x9
  __int64 v13; // x24
  unsigned __int16 *v14; // x2
  unsigned int v15; // t1
  __int64 v16; // x8
  unsigned __int64 v17; // x14
  char *v18; // x8
  unsigned int v19; // w23
  unsigned __int16 *v20; // x4
  unsigned int v21; // t1
  __int64 v22; // x13
  unsigned __int16 *v23; // x19
  unsigned __int16 *v24; // x13
  unsigned __int64 v25; // x16
  __int64 v26; // x1
  unsigned __int64 *v27; // x8
  unsigned __int16 *v28; // x6
  unsigned int v29; // t1
  __int64 v30; // x17
  unsigned __int16 *v31; // x20
  unsigned __int64 v32; // x17
  unsigned int *v33; // x0
  __int64 v34; // x26
  __int64 v35; // x28
  unsigned __int64 v36; // x24
  int v37; // w9
  unsigned int v38; // w27
  unsigned int v39; // w26
  __int64 result; // x0
  unsigned __int64 v41; // x0
  unsigned int v42; // w9
  unsigned __int64 *v43; // x28
  unsigned __int64 v44; // x0
  unsigned int v45; // w9
  __int64 v46; // x23
  __int64 v47; // x24
  unsigned __int64 *v48; // x23
  unsigned __int64 v49; // x27
  int v50; // w9
  unsigned __int64 v51; // x24
  __int64 v52; // x25
  __int64 v53; // x0
  unsigned int v54; // w26
  __int64 v55; // x10
  unsigned int v56; // w30
  unsigned int v57; // w28
  unsigned __int64 v58; // x21
  unsigned __int64 v59; // x22
  int v60; // w9
  unsigned __int16 *v61; // x10
  int v62; // w13
  unsigned __int64 v63; // x10
  unsigned __int64 v64; // x21
  int v65; // w11
  unsigned __int16 *v66; // x9
  unsigned __int64 v67; // x13
  unsigned __int64 v68; // x9
  unsigned int v69; // w27
  unsigned int v70; // w0
  __int64 v71; // x10
  unsigned int v72; // w11
  unsigned __int64 v73; // x27
  unsigned int v74; // w28
  __int64 v75; // x9
  unsigned int v76; // w30
  unsigned int v77; // w9
  unsigned int v78; // w9
  unsigned __int64 v79; // x10
  __int64 v80; // x13
  unsigned __int64 v81; // x9
  __int64 v82; // x10
  unsigned __int64 v83; // x10
  unsigned int v84; // w9
  __int64 v85; // x11
  unsigned __int64 *v86; // x12
  int v87; // w9
  unsigned __int64 v88; // x10
  unsigned int v89; // w9
  __int64 v90; // x11
  unsigned __int64 *v91; // x12
  int v92; // w9
  unsigned __int64 v93; // x10
  unsigned int v94; // w9
  __int64 v95; // x11
  __int64 *v96; // x12
  int v97; // w9
  __int64 v98; // x10
  unsigned int v99; // w9
  char *v100; // x10
  __int64 v101; // x8
  unsigned __int64 *v102; // [xsp+0h] [xbp-80h]
  unsigned int v103; // [xsp+Ch] [xbp-74h]
  unsigned int v104; // [xsp+10h] [xbp-70h]
  unsigned int v105; // [xsp+14h] [xbp-6Ch]
  unsigned __int16 *v106; // [xsp+18h] [xbp-68h]

  if ( a2 < 9 )
    return -70;
  v12 = a10 - 1;
  v13 = *(unsigned __int8 *)(a4 + a10 - 1);
  v15 = *a3;
  v14 = a3 + 2;
  v16 = 1 << (v15 - 1);
  v105 = v15;
  if ( !v15 )
    v16 = 1;
  v106 = &v14[2 * v16];
  v17 = v14[((unsigned __int64)(((*(_DWORD *)&v106[4 * v13 + 2] + 0x8000) & 0xFFFF0000) - *(_DWORD *)&v106[4 * v13 + 2]) >> ((unsigned int)(*(_DWORD *)&v106[4 * v13 + 2] + 0x8000) >> 16))
          + *(int *)&v106[4 * v13]];
  v18 = (char *)a1 + a2;
  v19 = *(unsigned __int8 *)(a6 + v12);
  v21 = *a5;
  v20 = a5 + 2;
  v22 = 1 << (v21 - 1);
  v104 = v21;
  if ( !v21 )
    v22 = 1;
  v23 = &v20[2 * v22];
  v24 = &v23[4 * *(unsigned __int8 *)(a6 + v12)];
  v25 = v20[((unsigned __int64)(((*((_DWORD *)v24 + 1) + 0x8000) & 0xFFFF0000) - *((_DWORD *)v24 + 1)) >> ((unsigned int)(*((_DWORD *)v24 + 1) + 0x8000) >> 16))
          + *(int *)v24];
  v26 = *(unsigned __int8 *)(a8 + v12);
  v27 = (unsigned __int64 *)(v18 - 8);
  v29 = *a7;
  v28 = a7 + 2;
  v30 = 1 << (v29 - 1);
  v103 = v29;
  if ( !v29 )
    v30 = 1;
  v31 = &v28[2 * v30];
  v32 = v28[((unsigned __int64)(((*(_DWORD *)&v31[4 * v26 + 2] + 0x8000) & 0xFFFF0000) - *(_DWORD *)&v31[4 * v26 + 2]) >> ((unsigned int)(*(_DWORD *)&v31[4 * v26 + 2] + 0x8000) >> 16))
          + *(int *)&v31[4 * v26]];
  v33 = (unsigned int *)(a9 + 8 * v12);
  v34 = byte_100674F60[v26];
  v35 = byte_100674F84[v13];
  v36 = ((unsigned __int64)(dword_100674FBC[v35] & (unsigned int)*((unsigned __int16 *)v33 + 3)) << v34)
      | dword_100674FBC[v34] & (unsigned int)*((unsigned __int16 *)v33 + 2);
  v37 = v35 + v34;
  if ( a11 )
  {
    if ( v19 > 0x37 )
    {
      v39 = *v33;
      v38 = v19 - 56;
      if ( v19 != 56 )
      {
        v44 = ((unsigned __int64)(dword_100674FBC[v38] & v39) << v37) | v36;
        v45 = v37 + v38;
        v46 = v45 >> 3;
        *a1 = v44;
        if ( (unsigned __int64 *)((char *)a1 + v46) <= v27 )
          v43 = (unsigned __int64 *)((char *)a1 + v46);
        else
          v43 = v27;
        v37 = v45 & 7;
        v36 = v44 >> (8 * (unsigned __int8)v46);
        v19 = 56;
        goto LABEL_19;
      }
    }
    else
    {
      LOBYTE(v38) = 0;
      v39 = *v33;
    }
    v43 = a1;
LABEL_19:
    v41 = ((unsigned __int64)(dword_100674FBC[v19] & (v39 >> v38)) << v37) | v36;
    v42 = v37 + v19;
    goto LABEL_20;
  }
  v41 = ((unsigned __int64)(dword_100674FBC[v19] & *v33) << v37) | v36;
  v42 = v37 + v19;
  v43 = a1;
LABEL_20:
  v47 = v42 >> 3;
  *v43 = v41;
  v48 = (unsigned __int64 *)((char *)v43 + v47);
  if ( (unsigned __int64 *)((char *)v43 + v47) > v27 )
    v48 = v27;
  v49 = v41 >> (8 * (unsigned __int8)v47);
  v50 = v42 & 7;
  v51 = a10 - 2;
  v102 = a1;
  if ( a10 >= 2 )
  {
    v52 = a9 + 8 * a10 - 16;
    do
    {
      v53 = *(unsigned __int8 *)(a8 + v51);
      v54 = *(unsigned __int8 *)(a6 + v51);
      v55 = *(unsigned __int8 *)(a4 + v51);
      v56 = byte_100674F60[v53];
      v57 = byte_100674F84[v55];
      v58 = (v25 + *(unsigned int *)&v23[4 * *(unsigned __int8 *)(a6 + v51) + 2]) >> 16;
      v59 = (unsigned __int64)((unsigned int)v25 & dword_100674FBC[v58]) << v50;
      v60 = v50 + v58;
      v25 = v20[(v25 >> ((unsigned int)(v25 + *(_DWORD *)&v23[4 * *(unsigned __int8 *)(a6 + v51) + 2]) >> 16))
              + *(int *)&v23[4 * *(unsigned __int8 *)(a6 + v51)]];
      v61 = &v106[4 * v55];
      v62 = *(_DWORD *)v61;
      v63 = (v17 + *((unsigned int *)v61 + 1)) >> 16;
      v64 = (unsigned __int64)((unsigned int)v17 & dword_100674FBC[v63]) << v60;
      v65 = v60 + v63;
      v17 = v14[(v17 >> v63) + v62];
      v66 = &v31[4 * v53];
      LODWORD(v63) = *(_DWORD *)v66;
      v67 = (v32 + *((unsigned int *)v66 + 1)) >> 16;
      v68 = v59 | v49 | v64 | ((unsigned __int64)((unsigned int)v32 & dword_100674FBC[v67]) << v65);
      v69 = v65 + v67;
      v32 = v28[(v32 >> v67) + (int)v63];
      v70 = v56 + v54 + v57;
      if ( v70 >= 0x1F )
      {
        v71 = v69 >> 3;
        *v48 = v68;
        if ( (unsigned __int64 *)((char *)v48 + v71) <= v27 )
          v48 = (unsigned __int64 *)((char *)v48 + v71);
        else
          v48 = v27;
        v69 &= 7u;
        v68 >>= 8 * (unsigned __int8)v71;
      }
      v72 = v69 + v56;
      v73 = ((unsigned __int64)(dword_100674FBC[v56] & (unsigned int)*(unsigned __int16 *)(v52 + 4)) << v69)
          | ((unsigned __int64)(dword_100674FBC[v57] & (unsigned int)*(unsigned __int16 *)(v52 + 6)) << ((unsigned __int8)v69 + (unsigned __int8)v56))
          | v68;
      v74 = v72 + v57;
      if ( v70 >= 0x39 )
      {
        v75 = v74 >> 3;
        *v48 = v73;
        if ( (unsigned __int64 *)((char *)v48 + v75) <= v27 )
          v48 = (unsigned __int64 *)((char *)v48 + v75);
        else
          v48 = v27;
        v74 &= 7u;
        v73 >>= 8 * (unsigned __int8)v75;
      }
      if ( a11 )
      {
        if ( v54 > 0x37 )
        {
          v77 = *(_DWORD *)v52;
          v76 = v54 - 56;
          if ( v54 != 56 )
          {
            v79 = ((unsigned __int64)(dword_100674FBC[v76] & v77) << v74) | v73;
            v80 = (v74 + v76) >> 3;
            *v48 = v79;
            if ( (unsigned __int64 *)((char *)v48 + v80) <= v27 )
              v48 = (unsigned __int64 *)((char *)v48 + v80);
            else
              v48 = v27;
            v74 = ((_BYTE)v74 + (_BYTE)v76) & 7;
            v73 = v79 >> (8 * (unsigned __int8)v80);
            v54 = 56;
          }
        }
        else
        {
          LOBYTE(v76) = 0;
          v77 = *(_DWORD *)v52;
        }
        v78 = v77 >> v76;
      }
      else
      {
        v78 = *(_DWORD *)v52;
      }
      v81 = ((unsigned __int64)(dword_100674FBC[v54] & v78) << v74) | v73;
      v82 = (v74 + v54) >> 3;
      *v48 = v81;
      if ( (unsigned __int64 *)((char *)v48 + v82) <= v27 )
        v48 = (unsigned __int64 *)((char *)v48 + v82);
      else
        v48 = v27;
      v49 = v81 >> (8 * (unsigned __int8)v82);
      --v51;
      v50 = ((_BYTE)v74 + (_BYTE)v54) & 7;
      v52 -= 8;
    }
    while ( v51 < a10 );
  }
  v83 = ((unsigned __int64)((unsigned int)v17 & dword_100674FBC[v105]) << v50) | v49;
  v84 = v50 + v105;
  v85 = v84 >> 3;
  *v48 = v83;
  v86 = (unsigned __int64 *)((char *)v48 + v85);
  if ( (unsigned __int64 *)((char *)v48 + v85) > v27 )
    v86 = v27;
  v87 = v84 & 7;
  v88 = ((unsigned __int64)((unsigned int)v25 & dword_100674FBC[v104]) << v87) | (v83 >> (8 * (unsigned __int8)v85));
  v89 = v87 + v104;
  v90 = v89 >> 3;
  *v86 = v88;
  v91 = (unsigned __int64 *)((char *)v86 + v90);
  if ( v91 > v27 )
    v91 = v27;
  v92 = v89 & 7;
  v93 = ((unsigned __int64)((unsigned int)v32 & dword_100674FBC[v103]) << v92) | (v88 >> (8 * (unsigned __int8)v90));
  v94 = v92 + v103;
  v95 = v94 >> 3;
  *v91 = v93;
  v96 = (__int64 *)((char *)v91 + v95);
  if ( v96 > (__int64 *)v27 )
    v96 = (__int64 *)v27;
  v97 = v94 & 7;
  v98 = (v93 >> (8 * (unsigned __int8)v95)) | (1LL << v97);
  v99 = v97 + 1;
  *v96 = v98;
  v100 = (char *)v96 + (v99 >> 3);
  if ( v100 > (char *)v27 )
    v100 = (char *)v27;
  if ( v100 >= (char *)v27 )
    return -70;
  v101 = (__int64)((v99 & 7) != 0 ? v100 + 1 : v100);
  result = v101 - (_QWORD)v102;
  if ( (unsigned __int64 *)v101 == v102 )
    return -70;
  return result;
}
