// _HUF_buildCTable_wksp @ 0x1004d2368
__int64 __fastcall HUF_buildCTable_wksp(
        __int64 a1,
        unsigned int *a2,
        unsigned int a3,
        unsigned int a4,
        __int64 a5,
        unsigned __int64 a6)
{
  unsigned __int64 v6; // x8
  unsigned __int64 v7; // x10
  _DWORD *v8; // x21
  _DWORD *v14; // x25
  __int64 v15; // x24
  unsigned int *v16; // x9
  __int64 v17; // x10
  unsigned int v18; // w11
  unsigned int v19; // t1
  unsigned int v20; // w12
  __int64 v21; // x8
  int v22; // w9
  _DWORD *v23; // x10
  __int64 v24; // x8
  char *v25; // x9
  unsigned int v26; // w11
  unsigned int v27; // w12
  __int64 v28; // x12
  __int64 v29; // x13
  unsigned int *v30; // x12
  __int64 v31; // x23
  __int64 v32; // x8
  int v33; // w9
  __int64 v34; // x12
  __int64 v35; // x14
  _WORD *v36; // x9
  int v37; // w16
  unsigned int v38; // w10
  __int64 v39; // x8
  int v40; // w11
  unsigned int v41; // w9
  unsigned __int64 v42; // x17
  int v43; // w16
  __int64 v44; // x1
  uint64x2_t v45; // q0
  _DWORD *v46; // x0
  unsigned __int64 v47; // x1
  int8x16_t v48; // q3
  int16x4_t v49; // d4
  __int64 v50; // x17
  __int64 v51; // x0
  __int64 v52; // x0
  _DWORD *v53; // x1
  int v54; // w2
  unsigned int v55; // w3
  unsigned int v56; // w4
  bool v57; // cf
  _BOOL4 v58; // w3
  int v59; // w4
  int v60; // w16
  unsigned int v61; // w3
  unsigned int v62; // w5
  bool v63; // cf
  int v64; // w3
  _DWORD *v65; // x5
  _DWORD *v66; // x3
  int v67; // w6
  _BYTE *v68; // x15
  __int64 v69; // x11
  _BYTE *v70; // x15
  unsigned int v71; // w17
  unsigned int v72; // w11
  char v73; // w15
  unsigned int v74; // w0
  int v75; // w16
  __int64 v76; // x13
  _BYTE *v77; // x1
  unsigned int v78; // t1
  __int64 v79; // x13
  int v80; // w14
  __int64 v81; // x12
  unsigned __int8 *v82; // x13
  int v83; // t1
  signed int v84; // w13
  __int128 v85; // q0
  unsigned __int8 *v86; // x15
  unsigned int v87; // w17
  unsigned int v88; // w1
  unsigned int v89; // t1
  int v90; // w0
  unsigned int v91; // w0
  unsigned __int64 v92; // x0
  __int64 v93; // x2
  unsigned int v94; // w1
  __int64 v95; // x3
  unsigned int v96; // w1
  __int64 v97; // x2
  int v98; // w5
  int v99; // w3
  int v100; // w3
  unsigned int v101; // w2
  int v102; // w1
  bool v103; // vf
  __int64 v104; // x8
  unsigned __int8 *v105; // x9
  unsigned int v106; // t1
  __int16 v107; // w8
  unsigned __int64 v108; // x12
  unsigned __int8 *v110; // x9
  __int64 v111; // x10
  __int64 v112; // x12
  unsigned int v113; // t1
  __int64 v114; // x8
  __int64 v115; // x10
  __int64 v116; // x12
  int v117; // w17
  int v118; // w0
  int v119; // w17
  int v120; // w16
  unsigned __int8 *v121; // x13
  int v122; // t1
  __int128 v123; // [xsp+0h] [xbp-A0h]
  __int128 v124; // [xsp+10h] [xbp-90h]
  __int128 v125; // [xsp+20h] [xbp-80h]
  unsigned __int64 v126; // [xsp+30h] [xbp-70h]
  _QWORD v127[3]; // [xsp+38h] [xbp-68h] BYREF
  __int16 v128; // [xsp+50h] [xbp-50h]

  v6 = -(int)a5 & 3LL;
  v7 = a6 - v6;
  if ( a6 >= v6 )
  {
    v8 = (_DWORD *)(a5 + v6);
  }
  else
  {
    v7 = 0;
    v8 = 0;
  }
  if ( v7 >> 8 < 0x13 )
    return -66;
  if ( a3 > 0xFF )
    return -46;
  v14 = v8 + 2;
  v15 = a3 + 1;
  bzero(v8, 0x1300u);
  v16 = a2;
  v17 = a3 + 1;
  do
  {
    v19 = *v16++;
    v18 = v19;
    v20 = 189 - __clz(v19);
    if ( v19 >= 0xA5 )
      v18 = v20;
    ++LOWORD(v8[v18 + 1024]);
    --v17;
  }
  while ( v17 );
  v21 = 0;
  v22 = *((unsigned __int16 *)v8 + 2430);
  do
  {
    v23 = &v8[v21];
    v22 += LOWORD(v8[v21 + 1214]);
    *((_WORD *)v23 + 2428) = v22;
    *((_WORD *)v23 + 2429) = v22;
    --v21;
  }
  while ( v21 != -191 );
  v24 = 0;
  v25 = (char *)v8 + 4102;
  do
  {
    v26 = a2[v24];
    v27 = 189 - __clz(v26);
    if ( v26 < 0xA5 )
      v27 = a2[v24];
    v28 = 4LL * v27;
    v29 = *(unsigned __int16 *)&v25[v28];
    *(_WORD *)&v25[v28] = v29 + 1;
    v30 = &v14[2 * v29];
    *v30 = v26;
    *((_BYTE *)v30 + 6) = v24++;
  }
  while ( v15 != v24 );
  v31 = 0x3FFFFFFFFFFFFFE6LL;
  do
  {
    v32 = LOWORD(v8[v31 + 1215]);
    v33 = HIWORD(v8[v31 + 1215]) - (_DWORD)v32;
    if ( v33 >= 2 )
      sub_1004D4088(&v14[2 * v32], 0, (unsigned int)(v33 - 1));
    ++v31;
  }
  while ( v31 * 4 );
  v34 = 0;
  v35 = (__int64)&_mh_execute_header + ((unsigned __int64)a3 << 32);
  v36 = &v8[2 * a3 + 3];
  do
  {
    v37 = *((_DWORD *)v36 - 1);
    --v34;
    v35 -= 0x100000000LL;
    v36 -= 4;
  }
  while ( !v37 );
  if ( a4 )
    v38 = a4;
  else
    v38 = 11;
  v39 = a3 + v34 + 1;
  v40 = a3 + v34 + 256;
  v8[514] = *((_DWORD *)v36 - 1) + v37;
  *v36 = 256;
  v36[4] = 256;
  v41 = a3 + v34 + 2;
  if ( v39 >= 2 )
  {
    v42 = 0;
    v43 = a3 - 1 + v34;
    if ( v40 <= 257 )
      v44 = 257;
    else
      v44 = (unsigned int)v40;
    v45 = (uint64x2_t)vdupq_n_s64(v44 - 257);
    v46 = v8 + 522;
    v47 = (v44 - 253) & 0xFFFFFFFFFFFFFFFCLL;
    do
    {
      v48 = (int8x16_t)vdupq_n_s64(v42);
      v49 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v45, (uint64x2_t)vorrq_s8(v48, (int8x16_t)xmmword_10055FB00)));
      if ( (vuzp1_s16(v49, *(int16x4_t *)v45.i8).u8[0] & 1) != 0 )
        *(v46 - 6) = 0x40000000;
      if ( (vuzp1_s16(v49, *(int16x4_t *)v45.i8).i8[2] & 1) != 0 )
        *(v46 - 4) = 0x40000000;
      if ( (vuzp1_s16(
              *(int16x4_t *)v45.i8,
              (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v45, (uint64x2_t)vorrq_s8(v48, (int8x16_t)xmmword_10055FAF0)))).i32[1]
          & 1) != 0 )
      {
        *(v46 - 2) = 0x40000000;
        *v46 = 0x40000000;
      }
      v42 += 4LL;
      v46 += 8;
    }
    while ( v47 != v42 );
    *v8 = 0x80000000;
    v50 = 257;
    if ( v40 <= 257 )
      v51 = 257;
    else
      v51 = (unsigned int)v40;
    v52 = v51 - 256;
    v53 = v8 + 516;
    v54 = 256;
    do
    {
      v55 = v14[2 * v43];
      v56 = v14[2 * v54];
      v57 = v55 >= v56;
      v58 = v55 < v56;
      if ( v57 )
        v59 = v54 + 1;
      else
        v59 = v54;
      if ( !v57 )
        v54 = v43;
      v60 = v43 - v58;
      v61 = v14[2 * v60];
      v62 = v14[2 * v59];
      v63 = v61 >= v62;
      if ( v61 < v62 )
        v64 = v60;
      else
        v64 = v59;
      v65 = &v14[2 * v54];
      v66 = &v14[2 * v64];
      v67 = !v63;
      *v53 = *v66 + *v65;
      v53 += 2;
      if ( v63 )
        v54 = v59 + 1;
      else
        v54 = v59;
      v43 = v60 - v67;
      *((_WORD *)v66 + 2) = v50;
      *((_WORD *)v65 + 2) = v50++;
      --v52;
    }
    while ( v52 );
    HIBYTE(v14[2 * v40 + 1]) = 0;
    v68 = (char *)&v8[2 * a3 + 513 + 2 * (unsigned int)v34] + 3;
    do
    {
      *v68 = HIBYTE(v14[2 * *(unsigned __int16 *)(v68 - 3) + 1]) + 1;
      v68 -= 8;
      --v40;
    }
    while ( v40 > 256 );
  }
  else
  {
    *v8 = 0x80000000;
    HIBYTE(v14[2 * v40 + 1]) = 0;
  }
  if ( (v39 & 0x8000000000000000LL) == 0 )
  {
    v69 = v41;
    v70 = (char *)v8 + 15;
    do
    {
      *v70 = HIBYTE(v14[2 * *(unsigned __int16 *)(v70 - 3) + 1]) + 1;
      v70 += 8;
      --v69;
    }
    while ( v69 );
  }
  v71 = HIBYTE(v14[2 * (unsigned int)v39 + 1]);
  v72 = v71;
  v73 = v71 - v38;
  if ( v71 > v38 )
  {
    v72 = v38;
    v74 = *((unsigned __int8 *)v14 + (v35 >> 29) + 7);
    if ( v38 >= v74 )
    {
      v75 = 0;
      v79 = v35 >> 32;
      LODWORD(v34) = a3 + v34 + 1;
    }
    else
    {
      v75 = 0;
      v34 = a3 + (unsigned int)v34 + 1;
      v76 = v34 << 32;
      v77 = (char *)&v8[2 * (int)v34 + 3] + 3;
      do
      {
        v75 += (1 << v73) + (-1 << (v71 - v74));
        *v77 = v38;
        v78 = (unsigned __int8)*(v77 - 8);
        v77 -= 8;
        LOBYTE(v74) = v78;
        v76 -= 0x100000000LL;
        LODWORD(v34) = v34 - 1;
      }
      while ( v38 < v78 );
      v79 = v76 >> 32;
    }
    v80 = v34 + 1;
    v81 = v79 + 1;
    v82 = (unsigned __int8 *)&v8[2 * v79 + 3] + 3;
    do
    {
      v83 = *v82;
      v82 -= 8;
      --v80;
      --v81;
    }
    while ( v38 == v83 );
    v84 = v75 >> v73;
    v126 = 0xF0F0F0F0F0F0F0F0LL;
    *(_QWORD *)&v85 = 0xF0F0F0F0F0F0F0F0LL;
    *((_QWORD *)&v85 + 1) = 0xF0F0F0F0F0F0F0F0LL;
    v124 = v85;
    v125 = v85;
    v123 = v85;
    if ( (v81 & 0x8000000000000000LL) == 0 )
    {
      v86 = (unsigned __int8 *)&v8[2 * v80 + 3] + 3;
      v87 = v38;
      do
      {
        v89 = *v86;
        v86 -= 8;
        v88 = v89;
        if ( v87 <= v89 )
        {
          v90 = v80;
        }
        else
        {
          *((_DWORD *)&v123 + v38 - v88) = v80;
          v90 = v80;
          v87 = v88;
        }
        --v80;
      }
      while ( v90 > 0 );
    }
    if ( v84 >= 1 )
    {
      do
      {
        v91 = __clz(v84);
        if ( v91 == 31 )
        {
LABEL_85:
          v92 = 1;
        }
        else
        {
          v92 = 32 - v91;
          while ( 1 )
          {
            v93 = *((unsigned int *)&v123 + v92);
            v94 = v92 - 1;
            if ( (_DWORD)v93 != -252645136 )
            {
              v95 = *((unsigned int *)&v123 + v94);
              if ( (_DWORD)v95 == -252645136 || v14[2 * v93] <= (unsigned int)(2 * v14[2 * v95]) )
                break;
            }
            --v92;
            if ( (v94 & 0xFFFFFFFE) == 0 )
              goto LABEL_85;
          }
          if ( v92 > 0xC )
            goto LABEL_90;
        }
        do
        {
          if ( *((_DWORD *)&v123 + v92) != -252645136 )
            break;
          ++v92;
        }
        while ( v92 != 13 );
LABEL_90:
        v96 = v92 - 1;
        v97 = *((unsigned int *)&v123 + (unsigned int)v92);
        v98 = *((_DWORD *)&v123 + (unsigned int)(v92 - 1));
        ++HIBYTE(v14[2 * v97 + 1]);
        if ( v98 == -252645136 )
          v99 = v97;
        else
          v99 = v98;
        *((_DWORD *)&v123 + v96) = v99;
        v100 = -252645136;
        if ( (_DWORD)v97 )
        {
          v101 = v97 - 1;
          if ( v38 - (_DWORD)v92 == HIBYTE(v14[2 * v101 + 1]) )
            v100 = v101;
          else
            v100 = -252645136;
        }
        v102 = -1 << v96;
        *((_DWORD *)&v123 + (unsigned int)v92) = v100;
        v103 = __OFADD__(v102, v84);
        v84 += v102;
      }
      while ( !((v84 < 0) ^ v103 | (v84 == 0)) );
    }
    if ( v84 < 0 )
    {
      v117 = DWORD1(v123);
      do
      {
        v118 = v117 + 1;
        v119 = v117 + 252645136;
        v120 = v84;
        while ( v119 )
        {
          --HIBYTE(v14[2 * v118++ + 1]);
          ++v119;
          v57 = __CFADD__(v120++, 1);
          if ( v57 )
            goto LABEL_100;
        }
        v117 = v81 + 2;
        v121 = (unsigned __int8 *)&v8[2 * (int)v81 + 3] + 3;
        LODWORD(v81) = v81 + 1;
        do
        {
          v122 = *v121;
          v121 -= 8;
          LODWORD(v81) = v81 - 1;
          --v117;
        }
        while ( v38 == v122 );
        --HIBYTE(v14[2 * v117 + 1]);
        v84 = v120 + 1;
      }
      while ( v120 <= -2 );
    }
  }
LABEL_100:
  if ( v72 > 0xC )
    return -1;
  v123 = 0u;
  WORD4(v124) = 0;
  *(_QWORD *)&v124 = 0;
  memset(v127, 0, sizeof(v127));
  v128 = 0;
  if ( (v39 & 0x8000000000000000LL) == 0 )
  {
    v104 = v41;
    v105 = (unsigned __int8 *)v8 + 15;
    do
    {
      v106 = *v105;
      v105 += 8;
      ++*((_WORD *)&v123 + v106);
      --v104;
    }
    while ( v104 );
  }
  if ( v72 )
  {
    v107 = 0;
    v108 = v72;
    do
    {
      *((_WORD *)v127 + v108) = v107;
      v107 = (unsigned __int16)(*((_WORD *)&v123 + v108) + v107) >> 1;
    }
    while ( v108-- > 1 );
  }
  v110 = (unsigned __int8 *)v8 + 15;
  v111 = a3 + 1;
  do
  {
    v112 = *(v110 - 1);
    v113 = *v110;
    v110 += 8;
    *(_QWORD *)(a1 + 8 + 8 * v112) = v113;
    --v111;
  }
  while ( v111 );
  v114 = 8;
  do
  {
    v115 = *(_QWORD *)(a1 + v114);
    v116 = *((unsigned __int16 *)v127 + (unsigned __int8)v115);
    *((_WORD *)v127 + (unsigned __int8)v115) = v116 + 1;
    if ( (_BYTE)v115 )
      *(_QWORD *)(a1 + v114) = (v116 << -(char)v115) | v115;
    v114 += 8;
    --v15;
  }
  while ( v15 );
  *(_BYTE *)a1 = v72;
  *(_BYTE *)(a1 + 1) = a3;
  *(_DWORD *)(a1 + 2) = 0;
  *(_WORD *)(a1 + 6) = 0;
  return v72;
}
