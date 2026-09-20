// _BrotliEncoderCompress @ 0x100203824
__int64 __fastcall BrotliEncoderCompress(
        int a1,
        int a2,
        int a3,
        unsigned __int64 a4,
        int *a5,
        unsigned __int64 *a6,
        _BYTE *a7)
{
  _WORD *v7; // x26
  unsigned __int64 *v8; // x24
  unsigned __int64 v9; // x9
  unsigned __int64 v10; // x28
  unsigned __int64 v11; // x25
  int v15; // w8
  unsigned int v16; // w22
  unsigned __int64 v17; // x25
  char v18; // w20
  int v19; // w8
  __int64 result; // x0
  __int64 v22; // x20
  int v23; // w0
  int v24; // w19
  char v25; // w19
  _WORD *v26; // x27
  char v27; // w12
  __int64 v28; // x8
  int v29; // w8
  __int64 v30; // x8
  __int64 v31; // x1
  __int64 v32; // x0
  _WORD *v33; // x22
  int v34; // w8
  int v35; // w8
  __int64 v36; // x23
  _WORD *v37; // x26
  __int64 v38; // x8
  unsigned int v39; // w10
  int32x4_t v40; // q0
  int v41; // w10
  void *v42; // x0
  int *v43; // x11
  int v44; // t1
  unsigned int v45; // w12
  int v46; // w9
  __int64 v47; // d0
  uint64x2_t v48; // off
  int v49; // w8
  uint64x2_t v50; // q0
  int v51; // w9
  _DWORD *v52; // x0
  int *v53; // x11
  int v54; // t1
  unsigned int v55; // w12
  char *v56; // x0
  __int64 *v57; // x9
  __int64 v58; // t1
  __int64 v59; // d0
  uint64x2_t v60; // off
  uint64x2_t v61; // q0
  int v62; // w9
  int *v63; // x11
  int v64; // t1
  unsigned int v65; // w12
  __int64 v66; // x8
  __int64 *v67; // x9
  __int64 v68; // t1
  char *v69; // x10
  size_t v70; // x1
  unsigned __int64 v71; // x27
  unsigned __int64 v72; // x22
  __int64 v73; // x24
  __int64 v74; // x20
  unsigned __int64 v75; // x8
  unsigned __int64 v76; // x19
  int v77; // w8
  __int64 v78; // x28
  unsigned __int64 v79; // x27
  unsigned __int64 v80; // x19
  __int64 v81; // x0
  unsigned __int64 v82; // x8
  unsigned __int64 v83; // x9
  __int64 v84; // x10
  __int64 v85; // x11
  __int64 v86; // x14
  char *v87; // x13
  unsigned int v88; // w15
  __int64 v89; // x17
  __int64 v90; // x12
  __int64 v91; // x11
  int v92; // w13
  unsigned __int64 v93; // x15
  unsigned __int64 v94; // x16
  unsigned __int64 v95; // x14
  __int64 v96; // x0
  unsigned __int64 v98; // x2
  unsigned __int8 *v99; // x4
  unsigned __int64 v100; // x5
  __int64 v101; // x6
  unsigned __int64 v102; // x7
  unsigned __int64 v103; // x3
  __int64 v104; // x26
  __int64 v105; // x30
  unsigned __int64 v106; // x2
  __int64 v107; // x1
  __int64 v108; // x5
  unsigned __int64 v109; // x6
  _DWORD *v110; // x13
  unsigned __int64 v111; // x20
  __int64 v112; // x25
  char *v113; // x26
  char *v114; // x0
  unsigned __int64 v115; // x22
  __int64 v116; // x26
  unsigned __int64 v117; // x8
  char *v118; // x9
  unsigned __int64 v119; // x27
  unsigned int v120; // w10
  unsigned int v121; // w11
  size_t v122; // x0
  char *v123; // x19
  unsigned __int64 v124; // x26
  int v125; // w8
  char v126; // w25
  unsigned __int64 v127; // x22
  char v128; // w9
  bool v129; // cc
  __int64 v130; // x20
  __int64 v131; // x8
  size_t v132; // x19
  int v133; // w9
  int v134; // w10
  int v135; // w11
  int v136; // w9
  _BYTE *v137; // x12
  __int64 v138; // x25
  _BOOL4 v139; // w11
  int v140; // w10
  int v141; // w9
  int v142; // w12
  int v143; // w11
  __int64 *v144; // x9
  __int64 v145; // t1
  __int64 *v146; // x9
  __int64 v147; // t1
  char *v148; // x10
  __int64 v149; // [xsp+8h] [xbp-3B8h]
  unsigned __int64 v150; // [xsp+40h] [xbp-380h]
  _WORD *v152; // [xsp+50h] [xbp-370h]
  unsigned __int8 v153; // [xsp+5Ch] [xbp-364h]
  char *__dst; // [xsp+60h] [xbp-360h]
  unsigned __int64 v155; // [xsp+68h] [xbp-358h]
  unsigned __int8 v156; // [xsp+74h] [xbp-34Ch]
  unsigned __int64 v157; // [xsp+78h] [xbp-348h]
  unsigned __int64 v158; // [xsp+80h] [xbp-340h]
  int v159; // [xsp+8Ch] [xbp-334h]
  unsigned __int64 v160; // [xsp+90h] [xbp-330h]
  __int64 v161; // [xsp+98h] [xbp-328h]
  char v162; // [xsp+A4h] [xbp-31Ch]
  char v163; // [xsp+A8h] [xbp-318h]
  unsigned __int64 v164; // [xsp+B0h] [xbp-310h]
  unsigned __int64 v165; // [xsp+B8h] [xbp-308h]
  unsigned __int64 v166; // [xsp+C0h] [xbp-300h]
  unsigned __int64 v167; // [xsp+D0h] [xbp-2F0h]
  unsigned __int64 v168; // [xsp+D8h] [xbp-2E8h]
  __int64 v169; // [xsp+E0h] [xbp-2E0h]
  __int64 v170; // [xsp+E8h] [xbp-2D8h]
  char *__src; // [xsp+F0h] [xbp-2D0h]
  __int64 v172; // [xsp+F8h] [xbp-2C8h]
  unsigned __int64 v173; // [xsp+100h] [xbp-2C0h]
  unsigned __int64 v174; // [xsp+100h] [xbp-2C0h]
  _OWORD v175[4]; // [xsp+110h] [xbp-2B0h] BYREF
  __int128 v176; // [xsp+150h] [xbp-270h]
  __int128 v177; // [xsp+160h] [xbp-260h]
  __int128 v178; // [xsp+170h] [xbp-250h]
  __int128 v179; // [xsp+180h] [xbp-240h]
  unsigned __int64 v180[6]; // [xsp+190h] [xbp-230h] BYREF
  _BYTE v181[48]; // [xsp+1C0h] [xbp-200h] BYREF
  _BYTE v182[48]; // [xsp+1F0h] [xbp-1D0h] BYREF
  __int128 v183; // [xsp+220h] [xbp-1A0h]
  __int128 v184; // [xsp+230h] [xbp-190h]
  __int128 v185; // [xsp+240h] [xbp-180h]
  __int128 v186; // [xsp+250h] [xbp-170h]
  __int128 v187; // [xsp+260h] [xbp-160h]
  unsigned __int64 v188; // [xsp+270h] [xbp-150h] BYREF
  unsigned __int64 v189; // [xsp+278h] [xbp-148h] BYREF
  unsigned __int64 v190; // [xsp+280h] [xbp-140h] BYREF
  _BYTE v191[32]; // [xsp+288h] [xbp-138h] BYREF
  __int128 v192; // [xsp+2A8h] [xbp-118h]
  __int128 v193; // [xsp+2B8h] [xbp-108h]
  __int128 v194; // [xsp+2C8h] [xbp-F8h]
  _OWORD v195[3]; // [xsp+2D8h] [xbp-E8h] BYREF
  void *v196[3]; // [xsp+308h] [xbp-B8h] BYREF
  __int128 v197; // [xsp+320h] [xbp-A0h]
  __int128 v198; // [xsp+330h] [xbp-90h] BYREF

  v7 = a7;
  v8 = a6;
  v9 = *a6;
  if ( !a4 )
  {
    if ( !v9 )
      return 0;
    *a6 = 1;
    *a7 = 6;
    return 1;
  }
  v10 = a4;
  if ( a4 + 4 * (a4 >> 14) + 6 >= a4 )
    v11 = a4 + 4 * (a4 >> 14) + 6;
  else
    v11 = 0;
  v158 = *a6;
  if ( !v9 )
    return 0;
  if ( a1 != 10 )
  {
    result = (__int64)BrotliEncoderCreateInstance(0, 0, 0);
    if ( result )
    {
      v22 = result;
      v180[0] = v10;
      *(_QWORD *)v191 = a5;
      *(_QWORD *)&v175[0] = *v8;
      v196[0] = v7;
      *(_QWORD *)&v198 = 0;
      if ( !*(_DWORD *)(result + 5452) )
      {
        *(_DWORD *)(result + 4) = a1;
        *(_DWORD *)(result + 8) = a2;
        *(_DWORD *)result = a3;
        *(_QWORD *)(result + 16) = (unsigned int)v10;
        if ( a2 >= 25 )
          *(_DWORD *)(result + 28) = 1;
      }
      v23 = BrotliEncoderCompressStream(
              result,
              2,
              v180,
              (const void **)v191,
              (size_t *)v175,
              v196,
              (unsigned __int64 *)&v198);
      if ( *(_DWORD *)(v22 + 5444) == 2 && !*(_QWORD *)(v22 + 5408) )
        v24 = v23;
      else
        v24 = 0;
      *v8 = v198;
      BrotliEncoderDestroyInstance((_QWORD *)v22);
      if ( !v24 )
        goto LABEL_234;
LABEL_232:
      if ( v11 && *v8 > v11 )
        goto LABEL_234;
      return 1;
    }
    return result;
  }
  v150 = v11;
  if ( a2 <= 16 )
    v15 = 16;
  else
    v15 = a2;
  if ( v15 >= 30 )
    v16 = 30;
  else
    v16 = v15;
  v197 = xmmword_100597410;
  v198 = xmmword_100597410;
  *(_QWORD *)v191 = 0xB00000000LL;
  if ( a4 >= 1LL << v16 )
    v17 = 1LL << v16;
  else
    v17 = a4;
  *(_DWORD *)&v191[28] = 0;
  *(_DWORD *)&v191[8] = 22;
  if ( v15 >= 23 )
    v18 = 23;
  else
    v18 = v15;
  *(_OWORD *)&v191[12] = 0u;
  sub_1002080D4(v195);
  *((_QWORD *)&v193 + 1) = 0;
  LODWORD(v194) = 64;
  *((_QWORD *)&v194 + 1) = 67108860;
  *(_DWORD *)&v191[8] = v16;
  v163 = v16;
  if ( a2 < 25 )
  {
    *(_DWORD *)&v191[4] = 10;
    v19 = v16;
    if ( v16 > 0x18 )
    {
      *(_DWORD *)&v191[8] = 24;
      v19 = 24;
    }
  }
  else
  {
    *(_DWORD *)&v191[28] = 1;
    *(_DWORD *)&v191[4] = 10;
    v19 = v16;
  }
  if ( *(_DWORD *)&v191[12] )
  {
    if ( *(int *)&v191[12] <= 16 )
      v19 = 16;
    else
      v19 = *(_DWORD *)&v191[12];
    if ( v19 >= 24 )
      v19 = 24;
  }
  else if ( (unsigned int)v19 >= 0x12 )
  {
    v19 = 18;
  }
  *(_DWORD *)&v191[12] = v19;
  sub_100207444(v191);
  v25 = v191[12];
  sub_100209BDC(v196, 0, 0, 0);
  if ( *(_DWORD *)&v191[28] )
  {
    v26 = v7;
    v27 = 17;
    v28 = 14;
LABEL_44:
    v161 = v28;
    goto LABEL_45;
  }
  v26 = v7;
  if ( v16 == 16 )
  {
    v27 = 0;
    v163 = 0;
    v28 = 1;
    goto LABEL_44;
  }
  if ( v16 == 17 )
  {
    v163 = 0;
    v27 = 1;
    v28 = 7;
    goto LABEL_44;
  }
  v27 = 2 * v16 - 33;
  v161 = 4;
  v163 = 0;
LABEL_45:
  v29 = *(_DWORD *)&v191[4];
  v162 = v27;
  if ( *(int *)&v191[4] >= 10 )
  {
    LODWORD(v192) = 10;
    v30 = 1LL << v191[8];
    if ( 1LL << v191[8] >= v17 )
      v30 = v17;
    v31 = 8 * v30 + 524344;
    goto LABEL_49;
  }
  if ( *(_DWORD *)&v191[4] == 4 )
  {
    if ( *(_QWORD *)&v191[16] >= 0x100000u )
    {
      LODWORD(v192) = 54;
      v31 = 4194360;
LABEL_49:
      v32 = sub_100209C18(v196, v31);
      goto LABEL_50;
    }
    goto LABEL_81;
  }
  if ( *(int *)&v191[4] <= 4 )
  {
LABEL_81:
    LODWORD(v192) = v29;
    goto LABEL_82;
  }
  if ( *(int *)&v191[8] <= 16 )
  {
    if ( *(_DWORD *)&v191[4] < 9u )
      v46 = 41;
    else
      v46 = 42;
    if ( *(_DWORD *)&v191[4] >= 7u )
      v29 = v46;
    else
      v29 = 40;
    goto LABEL_81;
  }
  if ( *(_DWORD *)&v191[8] < 0x13u || *(_QWORD *)&v191[16] < 0x100000u )
  {
    v139 = *(_DWORD *)&v191[4] < 7u;
    if ( *(_DWORD *)&v191[4] < 7u )
      v140 = 14;
    else
      v140 = 15;
    v141 = 5;
  }
  else
  {
    HIDWORD(v192) = 5;
    v139 = *(_DWORD *)&v191[4] < 7u;
    v140 = 15;
    v141 = 6;
  }
  if ( *(_DWORD *)&v191[4] >= 9u )
    v142 = 16;
  else
    v142 = 10;
  if ( v139 )
    v143 = 4;
  else
    v143 = v142;
  *(_QWORD *)&v192 = __PAIR64__(v140, v141);
  DWORD2(v192) = *(_DWORD *)&v191[4] - 1;
  LODWORD(v193) = v143;
  v29 = v141;
LABEL_82:
  v31 = 40;
  if ( v29 <= 5 )
  {
    if ( v29 <= 3 )
    {
      if ( v29 == 2 )
      {
        v31 = 262188;
      }
      else if ( v29 == 3 )
      {
        v31 = 262192;
      }
      goto LABEL_49;
    }
    if ( v29 != 4 )
    {
      v66 = 64;
      goto LABEL_256;
    }
LABEL_122:
    v31 = 524344;
    goto LABEL_49;
  }
  if ( v29 > 40 )
  {
    if ( v29 != 41 )
    {
      v31 = 1311792;
      goto LABEL_49;
    }
    goto LABEL_122;
  }
  if ( v29 != 6 )
    goto LABEL_122;
  v66 = 80;
LABEL_256:
  v31 = (((4LL << SBYTE8(v192)) | 2) << SBYTE4(v192)) + v66;
  if ( v31 )
    goto LABEL_49;
  v32 = 0;
LABEL_50:
  v170 = (1LL << v16) - 16;
  v155 = 1LL << (v18 + 1);
  v33 = (_WORD *)(v32 + 524328);
  v34 = v193;
  *(_OWORD *)v32 = v192;
  *(_DWORD *)(v32 + 16) = v34;
  v35 = *(_DWORD *)v32;
  v36 = v32;
  if ( *(int *)v32 <= 39 )
  {
    v37 = v26;
    switch ( v35 )
    {
      case 5:
        v47 = *(_QWORD *)(v32 + 4);
        v48.i64[0] = (unsigned int)v47;
        v48.i64[1] = HIDWORD(v47);
        v49 = 32 - v47;
        v50 = vshlq_u64((uint64x2_t)vdupq_n_s64(1u), v48);
        *(uint64x2_t *)(v32 + 40) = v50;
        *(_DWORD *)(v32 + 56) = v49;
        *(_DWORD *)(v32 + 60) = v50.i32[2] - 1;
        *(_DWORD *)(v32 + 20) = 0;
        sub_100207688(v32, 1, v17, a5);
        goto LABEL_132;
      case 6:
        *(_QWORD *)(v32 + 64) = 0xFFFFFFFFFFFFFFFFLL >> (-8 * *(_BYTE *)(v32 + 12));
        v59 = *(_QWORD *)(v32 + 4);
        v60.i64[0] = (unsigned int)v59;
        v60.i64[1] = HIDWORD(v59);
        *(_DWORD *)(v32 + 56) = 64 - v59;
        v61 = vshlq_u64((uint64x2_t)vdupq_n_s64(1u), v60);
        *(uint64x2_t *)(v32 + 40) = v61;
        *(_DWORD *)(v32 + 72) = v61.i32[2] - 1;
        *(_DWORD *)(v32 + 20) = 0;
        sub_1002076D8(v32, 1, v17, a5);
        goto LABEL_132;
      case 10:
        v38 = 0;
        v39 = (-1 << v191[8]) + 1;
        *(_QWORD *)(v32 + 40) = (unsigned int)~(-1 << v191[8]);
        *(_DWORD *)(v32 + 524336) = v39;
        *(_DWORD *)(v32 + 20) = 0;
        v40 = vdupq_n_s32(v39);
        do
        {
          *(int32x4_t *)(v32 + 48 + v38) = v40;
          v38 += 16;
        }
        while ( v38 != 0x80000 );
        goto LABEL_132;
    }
    goto LABEL_98;
  }
  v37 = v26;
  switch ( v35 )
  {
    case '(':
      if ( *(int *)&v191[4] >= 7 )
        v51 = 7;
      else
        v51 = 8;
      *(_QWORD *)(v32 + 524336) = (unsigned int)(v51 << (v191[4] - 4));
      *(_DWORD *)(v32 + 20) = 0;
      v52 = (_DWORD *)(v32 + 40);
      if ( v17 < 0x201 )
      {
        v53 = a5;
        do
        {
          v54 = *v53;
          v53 = (int *)((char *)v53 + 1);
          v55 = (unsigned int)(506832829 * v54) >> 17;
          v52[v55] = -858993460;
          *(_WORD *)(v36 + 131112 + 2LL * v55) = -13108;
          --v17;
        }
        while ( v17 );
        goto LABEL_114;
      }
      goto LABEL_113;
    case ')':
      if ( *(int *)&v191[4] >= 7 )
        v62 = 7;
      else
        v62 = 8;
      *(_QWORD *)(v32 + 524336) = (unsigned int)(v62 << (v191[4] - 4));
      *(_DWORD *)(v32 + 20) = 0;
      v52 = (_DWORD *)(v32 + 40);
      if ( v17 < 0x201 )
      {
        v63 = a5;
        do
        {
          v64 = *v63;
          v63 = (int *)((char *)v63 + 1);
          v65 = (unsigned int)(506832829 * v64) >> 17;
          v52[v65] = -858993460;
          *(_WORD *)(v36 + 131112 + 2LL * v65) = -13108;
          --v17;
        }
        while ( v17 );
        goto LABEL_114;
      }
LABEL_113:
      memset(v52, 204, 0x20000u);
      bzero((void *)(v36 + 131112), 0x10000u);
LABEL_114:
      bzero((void *)(v36 + 196648), 0x10000u);
      *v33 = 0;
      goto LABEL_132;
    case '*':
      if ( *(int *)&v191[4] >= 7 )
        v41 = 7;
      else
        v41 = 8;
      *(_QWORD *)(v32 + 1311784) = (unsigned int)(v41 << (v191[4] - 4));
      *(_DWORD *)(v32 + 20) = 0;
      v42 = (void *)(v32 + 40);
      if ( v17 >= 0x201 )
      {
        memset(v42, 204, 0x20000u);
        bzero((void *)(v36 + 131112), 0x10000u);
      }
      else
      {
        v43 = a5;
        do
        {
          v44 = *v43;
          v43 = (int *)((char *)v43 + 1);
          v45 = (unsigned int)(506832829 * v44) >> 17;
          *((_DWORD *)v42 + v45) = -858993460;
          *(_WORD *)(v36 + 131112 + 2LL * v45) = -13108;
          --v17;
        }
        while ( v17 );
      }
      bzero((void *)(v36 + 196648), 0x10000u);
      v56 = (char *)(v36 + 1310760);
      v70 = 1024;
      goto LABEL_131;
  }
LABEL_98:
  *(_DWORD *)(v32 + 20) = 0;
  if ( v35 > 3 )
  {
    if ( v35 == 4 )
    {
      v56 = (char *)(v32 + 40);
      if ( v17 <= 0x1000 )
      {
        v146 = (__int64 *)a5;
        do
        {
          v147 = *v146;
          v146 = (__int64 *)((char *)v146 + 1);
          v148 = &v56[4 * ((0xBD1E35A7BD000000LL * v147) >> 47)];
          *(_QWORD *)v148 = 0;
          *((_QWORD *)v148 + 1) = 0;
          --v17;
        }
        while ( v17 );
        goto LABEL_132;
      }
      v70 = 524304;
    }
    else
    {
      if ( v35 != 54 )
        goto LABEL_132;
      v56 = (char *)(v32 + 40);
      if ( v17 <= 0x8000 )
      {
        v67 = (__int64 *)a5;
        do
        {
          v68 = *v67;
          v67 = (__int64 *)((char *)v67 + 1);
          v69 = &v56[4 * ((unsigned __int64)(0x35A7BD1E35A7BD00LL * v68) >> 44)];
          *(_QWORD *)v69 = 0;
          *((_QWORD *)v69 + 1) = 0;
          --v17;
        }
        while ( v17 );
        goto LABEL_132;
      }
      v70 = 4194320;
    }
LABEL_131:
    bzero(v56, v70);
    goto LABEL_132;
  }
  if ( v35 == 2 )
  {
    v56 = (char *)(v32 + 40);
    if ( v17 <= 0x800 )
    {
      v144 = (__int64 *)a5;
      do
      {
        v145 = *v144;
        v144 = (__int64 *)((char *)v144 + 1);
        *(_DWORD *)&v56[((0xBD1E35A7BD000000LL * v145) >> 46) & 0x3FFFC] = 0;
        --v17;
      }
      while ( v17 );
      goto LABEL_132;
    }
    v70 = 262148;
    goto LABEL_131;
  }
  if ( v35 == 3 )
  {
    v56 = (char *)(v32 + 40);
    if ( v17 <= 0x800 )
    {
      v57 = (__int64 *)a5;
      do
      {
        v58 = *v57;
        v57 = (__int64 *)((char *)v57 + 1);
        *(_QWORD *)&v56[((0xBD1E35A7BD000000LL * v58) >> 46) & 0x3FFFC] = 0;
        --v17;
      }
      while ( v17 );
      goto LABEL_132;
    }
    v70 = 262152;
    goto LABEL_131;
  }
LABEL_132:
  v71 = 0;
  v72 = 0;
  v153 = 0;
  v156 = 0;
  v165 = 1LL << v25;
  v166 = v155 >> 3;
  *(_QWORD *)(v36 + 24) = 0;
  *(_QWORD *)(v36 + 32) = 0;
  *(_DWORD *)(v36 + 20) = 1;
  v73 = v36 + 524344;
  v74 = v36 + 48;
  v152 = v37;
  __dst = (char *)v37;
  v157 = v10;
  do
  {
    v164 = v71;
    v75 = v72 + v155;
    if ( v10 < v72 + v155 )
      v75 = v10;
    v168 = v75;
    v76 = v75 - v72;
    v190 = 0;
    v189 = 0;
    if ( *(int *)&v191[4] < 10 || (unsigned int)sub_10020E550(a5, v72, 0x7FFFFFFFFFFFFFFFLL, v76, 0.75) )
      v77 = 2;
    else
      v77 = 3;
    v159 = v77;
    v78 = 0;
    v169 = 0;
    v173 = 0;
    __src = 0;
    v167 = v76 / 0xC + 16;
    v160 = v72;
    v79 = v72;
    while ( 1 )
    {
      if ( v168 <= v79 )
      {
        v115 = v173;
        goto LABEL_199;
      }
      if ( v168 - v79 >= v165 )
        v80 = v165;
      else
        v80 = v168 - v79;
      if ( v80 == -1 )
        v81 = 0;
      else
        v81 = sub_100209C18(v196, 16 * (v80 + 1));
      v172 = v81;
      sub_1001E7E44(v81, v80 + 1);
      if ( v79 >= 0x80 && v80 >= 3 )
      {
        v82 = v79 - 127;
        v83 = v80 + v79 - 127;
        if ( v79 < v83 )
          v83 = v79;
        if ( v82 < v83 )
        {
          v84 = *(_QWORD *)(v36 + 40);
          do
          {
            v85 = v82 & 0x7FFFFFFFFFFFFFFFLL;
            if ( v79 - v82 <= 0xF )
              v86 = 15;
            else
              v86 = v79 - v82;
            v87 = (char *)a5 + v85;
            v88 = (unsigned int)(506832829 * *(int *)((char *)a5 + v85)) >> 15;
            v89 = *(unsigned int *)(v74 + 4LL * v88);
            v90 = 2 * (v82 & v84);
            v91 = v90 | 1;
            *(_DWORD *)(v74 + 4LL * v88) = v82;
            if ( v82 != v89 )
            {
              v93 = 0;
              v94 = 0;
              v95 = v84 - v86;
              v96 = 64;
              do
              {
                if ( v82 - v89 > v95 || v96 == 0 )
                  break;
                if ( v94 >= v93 )
                  v98 = v93;
                else
                  v98 = v94;
                v99 = (unsigned __int8 *)a5 + v89 + v98;
                v100 = 128 - v98;
                if ( 128 - v98 < 8 )
                {
                  v103 = 0;
LABEL_180:
                  v108 = v100 & 7;
                  if ( v108 )
                  {
                    v109 = v103 | v108;
                    while ( (unsigned __int8)v87[v98 + v103] == *v99 )
                    {
                      ++v99;
                      ++v103;
                      if ( !--v108 )
                      {
                        v103 = v109;
                        break;
                      }
                    }
                  }
                }
                else
                {
                  v101 = 0;
                  v102 = v100 >> 3;
                  v103 = v100 & 0xFFFFFFFFFFFFFFF8LL;
                  while ( 1 )
                  {
                    v104 = *(_QWORD *)&v99[v101];
                    v105 = *(_QWORD *)&v87[v98 + v101];
                    if ( v104 != v105 )
                      break;
                    v101 += 8;
                    if ( !--v102 )
                    {
                      v99 += v100 & 0xFFFFFFFFFFFFFFF8LL;
                      goto LABEL_180;
                    }
                  }
                  v103 = v101 + (__clz(__rbit64(v105 ^ v104)) >> 3);
                }
                v106 = v103 + v98;
                if ( v106 >= 0x80 )
                {
                  v110 = (_DWORD *)(v73 + 8 * (v89 & v84));
                  *(_DWORD *)(v73 + 4 * v90) = *v110;
                  v92 = v110[1];
                  goto LABEL_157;
                }
                v107 = 2 * (v89 & v84);
                if ( (unsigned __int8)v87[v106] <= (unsigned int)*((unsigned __int8 *)a5 + v89 + v106) )
                {
                  *(_DWORD *)(v73 + 4 * v91) = v89;
                  v93 = v106;
                  v91 = 2 * (v89 & v84);
                }
                else
                {
                  *(_DWORD *)(v73 + 4 * v90) = v89;
                  v90 = v107 | 1;
                  v94 = v106;
                  v107 |= 1uLL;
                }
                v89 = *(unsigned int *)(v73 + 4 * v107);
                --v96;
              }
              while ( v82 != v89 );
            }
            v92 = *(_DWORD *)(v36 + 524336);
            *(_DWORD *)(v73 + 4 * v90) = v92;
LABEL_157:
            *(_DWORD *)(v73 + 4 * v91) = v92;
            ++v82;
          }
          while ( v82 != v83 );
        }
      }
      v111 = sub_1001E8160(v196, v80, v79, a5, 0x7FFFFFFFFFFFFFFFLL, v191, v170, &v198, v36, v172) + v173;
      v112 = v167 <= v111 + 1 ? v111 + 1 : v167;
      if ( v169 == v112 )
      {
        v113 = __src;
      }
      else
      {
        v114 = (char *)sub_100209C18(v196, 16 * v112);
        v113 = v114;
        if ( __src )
        {
          memcpy(v114, __src, 16 * v173);
          sub_100209C40(v196, __src);
        }
        v169 = v112;
      }
      __src = v113;
      sub_1001E7E74(v80, v79, v170, v172, &v198, &v190, v191, &v113[16 * v173], &v189);
      v78 += v80;
      sub_100209C40(v196, v172);
      v115 = v111;
      if ( v111 > v166 )
        break;
      v79 += v80;
      v173 = v111;
      v74 = v36 + 48;
      if ( v189 > v166 )
        goto LABEL_199;
    }
    v74 = v36 + 48;
LABEL_199:
    v116 = v78;
    v117 = v190;
    v10 = v157;
    if ( v190 )
    {
      v118 = &__src[16 * v115];
      *(_DWORD *)v118 = v190;
      *(_QWORD *)(v118 + 4) = 0x8000000;
      *((_WORD *)v118 + 7) = 16;
      v119 = v164;
      if ( v117 > 5 )
      {
        if ( v117 > 0x81 )
        {
          if ( v117 > 0x841 )
          {
            if ( v117 >> 1 >= 0xC21 )
            {
              if ( v117 < 0x5842 )
                LOWORD(v120) = 22;
              else
                LOWORD(v120) = 23;
            }
            else
            {
              LOWORD(v120) = 21;
            }
          }
          else
          {
            v120 = (__clz(v117 - 66) ^ 0x1F) + 10;
          }
        }
        else
        {
          v121 = (__clz(v117 - 2) ^ 0x1F) - 1;
          v120 = ((v117 - 2) >> v121) + 2 * v121 + 2;
        }
      }
      else
      {
        LOWORD(v120) = v117;
      }
      ++v115;
      *((_WORD *)v118 + 6) = ((((0x520D40u >> (6 * ((unsigned __int16)v120 >> 3))) & 0xC0)
                             + 192 * ((unsigned __int16)v120 >> 3))
                            & 0xFFC7
                            | (8 * (v120 & 7)))
                           + 66;
      v189 += v117;
    }
    else
    {
      v119 = v164;
    }
    v174 = v116 + v160;
    v188 = v161;
    if ( !v116 )
    {
      v123 = (char *)sub_100209C18(v196, 16);
      *v123 = v162;
      v123[1] = v163;
      v125 = v188;
      *(_QWORD *)&v123[v188 >> 3] = (3LL << (v188 & 7)) | (unsigned __int8)v123[v188 >> 3];
      v188 = (v125 + 9) & 0xFFFFFFF8;
LABEL_224:
      v124 = v158;
      goto LABEL_225;
    }
    if ( !(unsigned int)sub_10020749C(a5, 0x7FFFFFFFFFFFFFFFLL, v160, v116, v189, v115) )
    {
      v198 = v197;
      v123 = (char *)sub_100209C18(v196, v116 + 16);
      *v123 = v162;
      v123[1] = v163;
      sub_1001F1820(v116 + v160 == v157, a5, v160, 0x7FFFFFFFFFFFFFFFLL, v116, &v188, v123);
      goto LABEL_224;
    }
    v176 = v194;
    v177 = v195[0];
    v178 = v195[1];
    v179 = v195[2];
    v175[0] = *(_OWORD *)v191;
    v175[1] = *(_OWORD *)&v191[16];
    v175[2] = v192;
    v175[3] = v193;
    sub_1001EB364(v180);
    sub_1001EB364(v181);
    sub_1001EB364(v182);
    v186 = 0u;
    v187 = 0u;
    v184 = 0u;
    v185 = 0u;
    v183 = 0u;
    sub_100209CEC(v196, a5, v160, 0x7FFFFFFFFFFFFFFFLL, v175, v153, v156, __src, v115, v159, v180);
    if ( (unsigned int)v176 >= 0x220 )
      v122 = 544;
    else
      v122 = (unsigned int)v176;
    sub_10020AAB8(v122);
    v123 = (char *)sub_100209C18(v196, 2 * v116 + 503);
    *v123 = v162;
    v123[1] = v163;
    LODWORD(v149) = v159;
    sub_1001EF2A8(
      v196,
      a5,
      v160,
      v116,
      0x7FFFFFFFFFFFFFFFLL,
      v153,
      v156,
      v116 + v160 == v157,
      v175,
      v149,
      __src,
      v115,
      v180,
      &v188,
      v123);
    if ( v116 + 4 < v188 >> 3 )
    {
      v198 = v197;
      *v123 = v162;
      v123[1] = v163;
      v188 = v161;
      sub_1001F1820(v116 + v160 == v157, a5, v160, 0x7FFFFFFFFFFFFFFFLL, v116, &v188, v123);
    }
    sub_1001EB374(v196, v180);
    sub_1001EB374(v196, v181);
    sub_1001EB374(v196, v182);
    sub_100209C40(v196, v183);
    *(_QWORD *)&v183 = 0;
    sub_100209C40(v196, v184);
    *(_QWORD *)&v184 = 0;
    sub_100209C40(v196, v185);
    *(_QWORD *)&v185 = 0;
    sub_100209C40(v196, v186);
    *(_QWORD *)&v186 = 0;
    sub_100209C40(v196, v187);
    v10 = v157;
    v124 = v158;
    v119 = v164;
    v74 = v36 + 48;
LABEL_225:
    v126 = v188;
    v127 = v188 >> 3;
    v128 = v123[v188 >> 3];
    if ( v174 < v10 )
    {
      v153 = *((_BYTE *)a5 + v174 - 1);
      v156 = *((_BYTE *)a5 + v174 - 2);
    }
    v197 = v198;
    v71 = v127 + v119;
    v162 = v128;
    if ( v71 <= v124 )
    {
      memcpy(__dst, v123, v188 >> 3);
      __dst += v127;
      v124 = v158;
    }
    sub_100209C40(v196, v123);
    sub_100209C40(v196, __src);
    v72 = v174;
    if ( v174 >= v10 )
      break;
    v163 = 0;
    v161 = v126 & 7;
  }
  while ( v71 <= v124 );
  v8 = a6;
  *a6 = v71;
  sub_100209C40(v196, v36);
  v129 = v71 > v124;
  v7 = v152;
  v11 = v150;
  if ( !v129 )
    goto LABEL_232;
LABEL_234:
  *v8 = 0;
  if ( v11 - 1 < v158 )
  {
    v130 = 0;
    *v7 = 801;
    v131 = 2;
    do
    {
      if ( v10 >= 0x1000000 )
        v132 = 0x1000000;
      else
        v132 = v10;
      if ( v10 <= 0x100000 )
        v133 = 1;
      else
        v133 = 2;
      if ( v10 <= 0x10000 )
        v133 = 0;
      v134 = 8 * v132 - 8;
      v135 = v134 | (2 * v133);
      v136 = v135 | (0x80000 << (4 * v133));
      v137 = (char *)v7 + v131;
      *v137 = v135;
      v137[1] = BYTE1(v134);
      v138 = v131 + 3;
      v137[2] = BYTE2(v136);
      if ( v10 > 0x100000 )
      {
        *((_BYTE *)v7 + v138) = HIBYTE(v136);
        v138 = v131 + 4;
      }
      memcpy((char *)v7 + v138, (char *)a5 + v130, v132);
      v131 = v138 + v132;
      v130 += v132;
      v10 -= v132;
    }
    while ( v10 );
    *((_BYTE *)v7 + v131) = 3;
    *v8 = v131 + 1;
    return 1;
  }
  return 0;
}
