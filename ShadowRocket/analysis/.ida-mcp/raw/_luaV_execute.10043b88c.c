// _luaV_execute @ 0x10043b88c
__int64 __fastcall luaV_execute(__int64 a1)
{
  unsigned __int64 v1; // x21
  __int64 v2; // x26
  unsigned __int64 v4; // x25
  __int64 v5; // x9
  unsigned __int64 v6; // x27
  unsigned __int64 v7; // x20
  unsigned int *v8; // x8
  unsigned __int64 v9; // x23
  char v10; // w8
  int v11; // w9
  unsigned __int64 v12; // kr00_8
  __int64 v13; // kr08_8
  _DWORD *v14; // x8
  int v15; // w9
  _DWORD *v16; // x9
  int v17; // w10
  _BOOL4 v18; // w9
  int v19; // w8
  unsigned int v20; // w22
  unsigned int v21; // w8
  _DWORD *v22; // x8
  int v23; // w24
  unsigned int v24; // w2
  __int64 v25; // x23
  __n128 *v26; // x22
  int v27; // w24
  unsigned __int64 v29; // x22
  unsigned __int64 v30; // x9
  unsigned __int64 v31; // x23
  int v32; // w8
  __int64 v33; // x0
  __int64 *v34; // x22
  unsigned __int64 v35; // x9
  double *v36; // x23
  int v37; // w8
  unsigned __int64 v38; // x8
  _DWORD *v39; // x1
  unsigned __int64 v40; // x9
  int v41; // w0
  __int64 v42; // x22
  __int64 v43; // x8
  __int64 v44; // x28
  _QWORD **v45; // x9
  unsigned __int8 *v46; // x10
  __int64 v47; // x11
  __int64 v48; // x12
  __int64 v49; // x12
  __int64 v50; // x22
  __int64 v51; // x20
  __int64 v52; // x0
  bool v53; // zf
  unsigned int v54; // w23
  __int64 v55; // x0
  unsigned __int64 v56; // x8
  uint64x2_t v57; // q0
  _DWORD *v58; // x10
  int8x16_t v59; // q1
  int16x4_t v60; // d2
  __int64 v61; // x8
  __int64 v62; // x1
  __int64 *v63; // x22
  int v64; // w8
  unsigned __int64 v65; // x22
  unsigned __int64 v66; // x9
  unsigned __int64 v67; // x23
  unsigned int *v68; // x8
  unsigned __int64 v69; // x8
  __int64 *v70; // x22
  unsigned __int64 v71; // x9
  double *v72; // x23
  int v73; // w8
  __int64 v74; // x8
  unsigned __int64 v75; // x10
  __int64 *v76; // x2
  __int64 v77; // x1
  __int64 v78; // x1
  unsigned __int64 v79; // x9
  __int64 *v80; // x22
  unsigned __int64 v81; // x9
  long double *v82; // x23
  __int64 *v83; // x22
  int v84; // w2
  unsigned __int64 v85; // x8
  __int64 v86; // x9
  unsigned __int64 v87; // x22
  unsigned __int64 v88; // x9
  unsigned __int64 v89; // x23
  unsigned __int64 v90; // x22
  unsigned __int64 v91; // x9
  unsigned __int64 v92; // x23
  __int64 *v93; // x22
  unsigned __int64 v94; // x9
  double *v95; // x23
  int v96; // w8
  unsigned __int64 v97; // x9
  __int64 *v98; // x22
  unsigned __int64 v99; // x9
  double *v100; // x23
  __int64 *v101; // x2
  unsigned __int64 v102; // x9
  __int64 v103; // x3
  _QWORD *v104; // x0
  __int64 v105; // x1
  unsigned __int64 v106; // x9
  _DWORD *v107; // x1
  unsigned __int64 v108; // x9
  unsigned int *v109; // x8
  unsigned __int64 v110; // x20
  __int64 v111; // x8
  __int64 v112; // x10
  __int64 v113; // x8
  __int64 v114; // x9
  unsigned __int64 v115; // x9
  int v116; // w10
  signed int v117; // w22
  signed int v118; // w10
  unsigned __int64 v119; // x22
  unsigned __int64 v120; // x9
  unsigned __int64 v121; // x23
  __int64 *v122; // x22
  unsigned __int64 v123; // x9
  double *v124; // x23
  int v125; // w8
  unsigned __int64 v126; // x22
  unsigned __int64 v127; // x9
  unsigned __int64 v128; // x23
  __int64 v129; // x8
  __int64 v130; // x8
  _OWORD *v131; // x9
  _OWORD *v132; // x8
  _OWORD *v133; // x9
  __int64 v134; // x8
  unsigned __int64 v135; // x22
  long double *v136; // x23
  __int128 v137; // q1
  unsigned int *v138; // x8
  __int64 v139; // x8
  __int64 v140; // x9
  __int64 v141; // x0
  __int64 v142; // x23
  __int64 *v143; // x24
  unsigned __int8 *v144; // x28
  __int64 v145; // x8
  __int64 v146; // x0
  __int64 *v147; // x24
  long double *v148; // x24
  unsigned __int64 *v149; // x24
  unsigned __int64 *v150; // x24
  double *v151; // x24
  double v152; // d2
  double v153; // d0
  double v154; // d1
  __int64 v155; // x8
  _DWORD *v156; // x11
  __int64 v157; // x12
  unsigned __int64 *v158; // x24
  __int64 *v159; // x24
  __int64 v160; // x8
  unsigned __int64 v161; // x10
  unsigned __int64 v162; // x11
  unsigned __int64 v163; // x9
  double v164; // d0
  __int64 v165; // x8
  unsigned __int64 v166; // x10
  unsigned __int64 v167; // x9
  unsigned int *v168; // x8
  __int64 v169; // x10
  _QWORD *v170; // x0
  __int64 *v171; // x1
  _DWORD *v172; // x2
  _OWORD *v173; // x3
  unsigned int v174; // w4
  long double *v175; // x24
  double *v176; // x24
  double *p_x; // x23
  double *v178; // x24
  double *v179; // x24
  double *v180; // x24
  double v181; // d8
  double *v182; // x24
  __int64 v183; // d0
  double v184; // d0
  double *v185; // x24
  unsigned __int64 v186; // x2
  unsigned __int64 *v187; // x20
  __int64 *v188; // x22
  unsigned __int64 v189; // x23
  __int64 v190; // x24
  unsigned __int64 v191; // x8
  __int64 *v192; // x9
  __int128 *v193; // x10
  __int128 v194; // t1
  char *v195; // x8
  __int64 result; // x0
  __int64 v197; // x0
  __int64 v198; // [xsp+0h] [xbp-90h]
  __int64 v199; // [xsp+8h] [xbp-88h]
  double v200; // [xsp+10h] [xbp-80h] BYREF
  __int64 v201; // [xsp+18h] [xbp-78h] BYREF
  unsigned __int64 v202; // [xsp+20h] [xbp-70h] BYREF
  long double __x; // [xsp+28h] [xbp-68h] BYREF

  v4 = *(_QWORD *)(a1 + 32);
LABEL_2:
  v5 = **(_QWORD **)v4;
  v6 = *(_QWORD *)(*(_QWORD *)(v5 + 24) + 48LL);
  v7 = *(_QWORD *)(v4 + 32);
  v198 = v5;
  v199 = v5 + 32;
  while ( 2 )
  {
    v8 = *(unsigned int **)(v4 + 40);
    *(_QWORD *)(v4 + 40) = v8 + 1;
    v9 = *v8;
    v10 = *(_BYTE *)(a1 + 200);
    if ( (v10 & 0xC) != 0 )
    {
      v11 = *(_DWORD *)(a1 + 192) - 1;
      *(_DWORD *)(a1 + 192) = v11;
      if ( (v10 & 4) != 0 || !v11 )
      {
        luaG_traceexec(a1);
        v7 = *(_QWORD *)(v4 + 32);
      }
    }
    v12 = v1;
    v13 = v2;
    v2 = (unsigned __int8)(v9 >> 6);
    v1 = v7 + 16 * v2;
    switch ( v9 & 0x3F )
    {
      case 0uLL:
        *(_OWORD *)v1 = *(_OWORD *)(v7 + ((v9 >> 19) & 0x1FF0));
        continue;
      case 1uLL:
        v69 = (v9 >> 10) & 0x3FFFF0;
        goto LABEL_132;
      case 2uLL:
        v68 = *(unsigned int **)(v4 + 40);
        *(_QWORD *)(v4 + 40) = v68 + 1;
        v69 = ((unsigned __int64)*v68 >> 2) & 0x3FFFFFF0;
LABEL_132:
        *(_OWORD *)v1 = *(_OWORD *)(v6 + v69);
        continue;
      case 3uLL:
        *(_DWORD *)v1 = (unsigned int)v9 >> 23;
        *(_DWORD *)(v1 + 8) = 1;
        if ( (v9 & 0x7FC000) == 0 )
          continue;
        goto LABEL_125;
      case 4uLL:
        v56 = 0;
        v57 = (uint64x2_t)vdupq_n_s64(v9 >> 23);
        v58 = (_DWORD *)(v7 + 16 * v2 + 40);
        do
        {
          v59 = (int8x16_t)vdupq_n_s64(v56);
          v60 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v57, (uint64x2_t)vorrq_s8(v59, (int8x16_t)xmmword_10055FB00)));
          if ( (vuzp1_s16(v60, *(int16x4_t *)v57.i8).u8[0] & 1) != 0 )
            *(v58 - 8) = 0;
          if ( (vuzp1_s16(v60, *(int16x4_t *)v57.i8).i8[2] & 1) != 0 )
            *(v58 - 4) = 0;
          if ( (vuzp1_s16(
                  *(int16x4_t *)v57.i8,
                  (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                    v57,
                                                    (uint64x2_t)vorrq_s8(v59, (int8x16_t)xmmword_10055FAF0)))).i32[1]
              & 1) != 0 )
          {
            *v58 = 0;
            v58[4] = 0;
          }
          v56 += 4LL;
          v58 += 16;
        }
        while ( (((unsigned __int16)(v9 >> 23) + 4) & 0x3FC) != v56 );
        continue;
      case 5uLL:
        *(_OWORD *)v1 = *(_OWORD *)**(_QWORD **)(v199 + ((v9 >> 20) & 0xFF8));
        continue;
      case 6uLL:
        v77 = **(_QWORD **)(v199 + ((v9 >> 20) & 0xFF8));
        if ( (v9 & 0x400000) != 0 )
          v97 = v6;
        else
          v97 = v7;
        v76 = (__int64 *)(v97 + 16LL * (unsigned __int8)(v9 >> 14));
        goto LABEL_188;
      case 7uLL:
        v61 = (v9 >> 19) & 0x1FF0;
        goto LABEL_127;
      case 8uLL:
        v105 = **(_QWORD **)(v199 + 8 * v2);
        if ( (v9 & 0x80000000) == 0LL )
          v101 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v101 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v106 = v6;
        else
          v106 = v7;
        v103 = v106 + 16LL * (unsigned __int8)(v9 >> 14);
        v104 = (_QWORD *)a1;
        goto LABEL_211;
      case 9uLL:
        v62 = *(_QWORD *)(v199 + ((v9 >> 20) & 0xFF8));
        *(_OWORD *)*(_QWORD *)v62 = *(_OWORD *)v1;
        if ( (*(_BYTE *)(*(_QWORD *)v62 + 8LL) & 0x40) != 0 && *(_QWORD *)v62 == v62 + 16 )
          luaC_upvalbarrier_(a1, v62);
        continue;
      case 0xAuLL:
        if ( (v9 & 0x80000000) == 0LL )
          v101 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v101 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v102 = v6;
        else
          v102 = v7;
        v103 = v102 + 16LL * (unsigned __int8)(v9 >> 14);
        v104 = (_QWORD *)a1;
        v105 = v7 + 16LL * (unsigned __int8)(v9 >> 6);
LABEL_211:
        luaV_settable(v104, v105, v101, v103);
        goto LABEL_421;
      case 0xBuLL:
        v50 = ((unsigned int)v9 >> 14) & 0x1FF;
        v51 = luaH_new(a1);
        *(_QWORD *)v1 = v51;
        *(_DWORD *)(v1 + 8) = 69;
        v52 = (unsigned int)v9 >> 23;
        if ( (_DWORD)v52 )
          v53 = 0;
        else
          v53 = (_DWORD)v50 == 0;
        if ( !v53 )
        {
          v54 = luaO_fb2int(v52);
          v55 = luaO_fb2int(v50);
          luaH_resize(a1, v51, v54, v55);
        }
        if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) < 1 )
          goto LABEL_421;
        goto LABEL_281;
      case 0xCuLL:
        v61 = (v9 >> 19) & 0x1FF0;
        *(_OWORD *)(v1 + 16) = *(_OWORD *)(v7 + v61);
LABEL_127:
        if ( (v9 & 0x400000) != 0 )
          v75 = v6;
        else
          v75 = v7;
        v76 = (__int64 *)(v75 + 16LL * (unsigned __int8)(v9 >> 14));
        v77 = v7 + v61;
LABEL_188:
        luaV_gettable((_QWORD *)a1, v77, v76, (_OWORD *)(v7 + 16LL * (unsigned __int8)(v9 >> 6)));
        goto LABEL_421;
      case 0xDuLL:
        if ( (v9 & 0x80000000) == 0LL )
          v93 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v93 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v94 = v6;
        else
          v94 = v7;
        v95 = (double *)(v94 + 16LL * (unsigned __int8)(v9 >> 14));
        v96 = *((_DWORD *)v93 + 2);
        if ( v96 == 3 )
        {
          __x = *(double *)v93;
        }
        else
        {
          if ( v96 == 19 && *((_DWORD *)v95 + 2) == 19 )
          {
            v38 = *(_QWORD *)v95 + *v93;
            goto LABEL_353;
          }
          if ( !(unsigned int)luaV_tonumber_(v93, &__x) )
            goto LABEL_412;
        }
        if ( *((_DWORD *)v95 + 2) == 3 )
        {
          v179 = v95;
LABEL_405:
          v164 = __x + *v179;
          goto LABEL_408;
        }
        v179 = (double *)&v202;
        if ( (unsigned int)luaV_tonumber_(v95, (double *)&v202) )
          goto LABEL_405;
LABEL_412:
        v170 = (_QWORD *)a1;
        v171 = v93;
        v172 = v95;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 6;
        goto LABEL_420;
      case 0xEuLL:
        if ( (v9 & 0x80000000) == 0LL )
          v34 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v34 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v35 = v6;
        else
          v35 = v7;
        v36 = (double *)(v35 + 16LL * (unsigned __int8)(v9 >> 14));
        v37 = *((_DWORD *)v34 + 2);
        if ( v37 == 3 )
        {
          __x = *(double *)v34;
        }
        else
        {
          if ( v37 == 19 && *((_DWORD *)v36 + 2) == 19 )
          {
            v38 = *v34 - *(_QWORD *)v36;
            goto LABEL_353;
          }
          if ( !(unsigned int)luaV_tonumber_(v34, &__x) )
            goto LABEL_410;
        }
        if ( *((_DWORD *)v36 + 2) == 3 )
        {
          v176 = v36;
LABEL_401:
          v164 = __x - *v176;
          goto LABEL_408;
        }
        v176 = (double *)&v202;
        if ( (unsigned int)luaV_tonumber_(v36, (double *)&v202) )
          goto LABEL_401;
LABEL_410:
        v170 = (_QWORD *)a1;
        v171 = v34;
        v172 = v36;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 7;
        goto LABEL_420;
      case 0xFuLL:
        if ( (v9 & 0x80000000) == 0LL )
          v70 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v70 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v71 = v6;
        else
          v71 = v7;
        v72 = (double *)(v71 + 16LL * (unsigned __int8)(v9 >> 14));
        v73 = *((_DWORD *)v70 + 2);
        if ( v73 == 3 )
        {
          __x = *(double *)v70;
        }
        else
        {
          if ( v73 == 19 && *((_DWORD *)v72 + 2) == 19 )
          {
            v38 = *(_QWORD *)v72 * *v70;
            goto LABEL_353;
          }
          if ( !(unsigned int)luaV_tonumber_(v70, &__x) )
            goto LABEL_411;
        }
        if ( *((_DWORD *)v72 + 2) == 3 )
        {
          v178 = v72;
LABEL_403:
          v164 = __x * *v178;
          goto LABEL_408;
        }
        v178 = (double *)&v202;
        if ( (unsigned int)luaV_tonumber_(v72, (double *)&v202) )
          goto LABEL_403;
LABEL_411:
        v170 = (_QWORD *)a1;
        v171 = v70;
        v172 = v72;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 8;
        goto LABEL_420;
      case 0x10uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v29 = v7 + 16 * (v9 >> 23);
        else
          v29 = v6 + 16LL * (unsigned __int8)(v9 >> 23);
        if ( (v9 & 0x400000) != 0 )
          v30 = v6;
        else
          v30 = v7;
        v31 = v30 + 16LL * (unsigned __int8)(v9 >> 14);
        v32 = *(_DWORD *)(v29 + 8);
        if ( v32 == 3 )
        {
          __x = *(double *)v29;
        }
        else
        {
          if ( v32 == 19 && *(_DWORD *)(v31 + 8) == 19 )
          {
            v33 = luaV_mod(a1, *(_QWORD *)v29, *(_QWORD *)v31);
            goto LABEL_253;
          }
          if ( !(unsigned int)luaV_tonumber_((_DWORD *)v29, &__x) )
          {
LABEL_409:
            v170 = (_QWORD *)a1;
            v171 = (__int64 *)v29;
            v172 = (_DWORD *)v31;
            v173 = (_OWORD *)(v7 + 16 * v2);
            v174 = 9;
            goto LABEL_420;
          }
        }
        if ( *(_DWORD *)(v31 + 8) == 3 )
        {
          v175 = (long double *)v31;
        }
        else
        {
          v175 = (long double *)&v202;
          if ( !(unsigned int)luaV_tonumber_((_DWORD *)v31, (double *)&v202) )
            goto LABEL_409;
        }
        v181 = *v175;
        v164 = fmod(__x, *v175);
        if ( v181 * v164 < 0.0 )
          v164 = v181 + v164;
LABEL_408:
        *(double *)v1 = v164;
        *(_DWORD *)(v1 + 8) = 3;
        continue;
      case 0x11uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v80 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v80 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v81 = v6;
        else
          v81 = v7;
        v82 = (long double *)(v81 + 16LL * (unsigned __int8)(v9 >> 14));
        if ( *((_DWORD *)v80 + 2) == 3 )
        {
          __x = *(double *)v80;
        }
        else if ( !(unsigned int)luaV_tonumber_(v80, &__x) )
        {
          goto LABEL_369;
        }
        if ( *((_DWORD *)v82 + 2) == 3 )
        {
          v148 = v82;
LABEL_336:
          v164 = pow(__x, *v148);
          goto LABEL_408;
        }
        v148 = (long double *)&v202;
        if ( (unsigned int)luaV_tonumber_(v82, (double *)&v202) )
          goto LABEL_336;
LABEL_369:
        v170 = (_QWORD *)a1;
        v171 = v80;
        v172 = v82;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 10;
        goto LABEL_420;
      case 0x12uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v98 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v98 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v99 = v6;
        else
          v99 = v7;
        v100 = (double *)(v99 + 16LL * (unsigned __int8)(v9 >> 14));
        if ( *((_DWORD *)v98 + 2) == 3 )
        {
          __x = *(double *)v98;
        }
        else if ( !(unsigned int)luaV_tonumber_(v98, &__x) )
        {
          goto LABEL_372;
        }
        if ( *((_DWORD *)v100 + 2) == 3 )
        {
          v151 = v100;
LABEL_342:
          v164 = __x / *v151;
          goto LABEL_408;
        }
        v151 = (double *)&v202;
        if ( (unsigned int)luaV_tonumber_(v100, (double *)&v202) )
          goto LABEL_342;
LABEL_372:
        v170 = (_QWORD *)a1;
        v171 = v98;
        v172 = v100;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 11;
        goto LABEL_420;
      case 0x13uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v122 = (__int64 *)(v7 + 16 * (v9 >> 23));
        else
          v122 = (__int64 *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v123 = v6;
        else
          v123 = v7;
        v124 = (double *)(v123 + 16LL * (unsigned __int8)(v9 >> 14));
        v125 = *((_DWORD *)v122 + 2);
        if ( v125 == 3 )
        {
          __x = *(double *)v122;
LABEL_394:
          if ( *((_DWORD *)v124 + 2) == 3 )
          {
            v180 = v124;
LABEL_407:
            v164 = floor(__x / *v180);
            goto LABEL_408;
          }
          v180 = (double *)&v202;
          if ( (unsigned int)luaV_tonumber_(v124, (double *)&v202) )
            goto LABEL_407;
LABEL_413:
          v170 = (_QWORD *)a1;
          v171 = v122;
          v172 = v124;
          v173 = (_OWORD *)(v7 + 16 * v2);
          v174 = 12;
          goto LABEL_420;
        }
        if ( v125 != 19 || *((_DWORD *)v124 + 2) != 19 )
        {
          if ( (unsigned int)luaV_tonumber_(v122, &__x) )
            goto LABEL_394;
          goto LABEL_413;
        }
        v33 = luaV_div(a1, *v122, *(_QWORD *)v124);
LABEL_253:
        *(_QWORD *)v1 = v33;
LABEL_354:
        *(_DWORD *)(v1 + 8) = 19;
        continue;
      case 0x14uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v87 = v7 + 16 * (v9 >> 23);
        else
          v87 = v6 + 16LL * (unsigned __int8)(v9 >> 23);
        if ( (v9 & 0x400000) != 0 )
          v88 = v6;
        else
          v88 = v7;
        v89 = v88 + 16LL * (unsigned __int8)(v9 >> 14);
        if ( *(_DWORD *)(v87 + 8) == 19 )
        {
          __x = *(double *)v87;
        }
        else if ( !luaV_tointeger((double *)v87, &__x, 0) )
        {
          goto LABEL_370;
        }
        if ( *(_DWORD *)(v89 + 8) == 19 )
        {
          v149 = (unsigned __int64 *)v89;
LABEL_338:
          v38 = *v149 & *(_QWORD *)&__x;
          goto LABEL_353;
        }
        v149 = &v202;
        if ( luaV_tointeger((double *)v89, &v202, 0) )
          goto LABEL_338;
LABEL_370:
        v170 = (_QWORD *)a1;
        v171 = (__int64 *)v87;
        v172 = (_DWORD *)v89;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 13;
        goto LABEL_420;
      case 0x15uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v90 = v7 + 16 * (v9 >> 23);
        else
          v90 = v6 + 16LL * (unsigned __int8)(v9 >> 23);
        if ( (v9 & 0x400000) != 0 )
          v91 = v6;
        else
          v91 = v7;
        v92 = v91 + 16LL * (unsigned __int8)(v9 >> 14);
        if ( *(_DWORD *)(v90 + 8) == 19 )
        {
          __x = *(double *)v90;
        }
        else if ( !luaV_tointeger((double *)v90, &__x, 0) )
        {
          goto LABEL_371;
        }
        if ( *(_DWORD *)(v92 + 8) == 19 )
        {
          v150 = (unsigned __int64 *)v92;
LABEL_340:
          v38 = *v150 | *(_QWORD *)&__x;
          goto LABEL_353;
        }
        v150 = &v202;
        if ( luaV_tointeger((double *)v92, &v202, 0) )
          goto LABEL_340;
LABEL_371:
        v170 = (_QWORD *)a1;
        v171 = (__int64 *)v90;
        v172 = (_DWORD *)v92;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 14;
        goto LABEL_420;
      case 0x16uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v119 = v7 + 16 * (v9 >> 23);
        else
          v119 = v6 + 16LL * (unsigned __int8)(v9 >> 23);
        if ( (v9 & 0x400000) != 0 )
          v120 = v6;
        else
          v120 = v7;
        v121 = v120 + 16LL * (unsigned __int8)(v9 >> 14);
        if ( *(_DWORD *)(v119 + 8) == 19 )
        {
          __x = *(double *)v119;
        }
        else if ( !luaV_tointeger((double *)v119, &__x, 0) )
        {
          goto LABEL_373;
        }
        if ( *(_DWORD *)(v121 + 8) == 19 )
        {
          v158 = (unsigned __int64 *)v121;
LABEL_344:
          v38 = *v158 ^ *(_QWORD *)&__x;
          goto LABEL_353;
        }
        v158 = &v202;
        if ( luaV_tointeger((double *)v121, &v202, 0) )
          goto LABEL_344;
LABEL_373:
        v170 = (_QWORD *)a1;
        v171 = (__int64 *)v119;
        v172 = (_DWORD *)v121;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 15;
        goto LABEL_420;
      case 0x17uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v126 = v7 + 16 * (v9 >> 23);
        else
          v126 = v6 + 16LL * (unsigned __int8)(v9 >> 23);
        if ( (v9 & 0x400000) != 0 )
          v127 = v6;
        else
          v127 = v7;
        v128 = v127 + 16LL * (unsigned __int8)(v9 >> 14);
        if ( *(_DWORD *)(v126 + 8) == 19 )
        {
          __x = *(double *)v126;
        }
        else if ( !luaV_tointeger((double *)v126, &__x, 0) )
        {
          goto LABEL_374;
        }
        if ( *(_DWORD *)(v128 + 8) == 19 )
        {
          v159 = (__int64 *)v128;
        }
        else
        {
          v159 = (__int64 *)&v202;
          if ( !luaV_tointeger((double *)v128, &v202, 0) )
          {
LABEL_374:
            v170 = (_QWORD *)a1;
            v171 = (__int64 *)v126;
            v172 = (_DWORD *)v128;
            v173 = (_OWORD *)(v7 + 16 * v2);
            v174 = 16;
            goto LABEL_420;
          }
        }
        v165 = *v159;
        v166 = *(_QWORD *)&__x << *v159;
        if ( (unsigned __int64)*v159 > 0x3F )
          v166 = 0;
        v167 = *(_QWORD *)&__x >> -(char)v165;
        if ( (unsigned __int64)v165 < 0xFFFFFFFFFFFFFFC1LL )
          v167 = 0;
        if ( v165 < 0 )
          v38 = v167;
        else
          v38 = v166;
LABEL_353:
        *(_QWORD *)v1 = v38;
        goto LABEL_354;
      case 0x18uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v65 = v7 + 16 * (v9 >> 23);
        else
          v65 = v6 + 16LL * (unsigned __int8)(v9 >> 23);
        if ( (v9 & 0x400000) != 0 )
          v66 = v6;
        else
          v66 = v7;
        v67 = v66 + 16LL * (unsigned __int8)(v9 >> 14);
        if ( *(_DWORD *)(v65 + 8) == 19 )
        {
          __x = *(double *)v65;
        }
        else if ( !luaV_tointeger((double *)v65, &__x, 0) )
        {
          goto LABEL_368;
        }
        if ( *(_DWORD *)(v67 + 8) == 19 )
        {
          v147 = (__int64 *)v67;
        }
        else
        {
          v147 = (__int64 *)&v202;
          if ( !luaV_tointeger((double *)v67, &v202, 0) )
          {
LABEL_368:
            v170 = (_QWORD *)a1;
            v171 = (__int64 *)v65;
            v172 = (_DWORD *)v67;
            v173 = (_OWORD *)(v7 + 16 * v2);
            v174 = 17;
            goto LABEL_420;
          }
        }
        v160 = *v147;
        v161 = -*v147;
        v162 = *(_QWORD *)&__x << v161;
        if ( v161 > 0x3F )
          v162 = 0;
        v163 = *(_QWORD *)&__x >> v160;
        if ( v161 < 0xFFFFFFFFFFFFFFC1LL )
          v163 = 0;
        if ( v160 >= 1 )
          v38 = v163;
        else
          v38 = v162;
        goto LABEL_353;
      case 0x19uLL:
        v63 = (__int64 *)(v7 + ((v9 >> 19) & 0x1FF0));
        v64 = *((_DWORD *)v63 + 2);
        if ( v64 == 3 )
        {
          p_x = (double *)(v7 + ((v9 >> 19) & 0x1FF0));
LABEL_389:
          v164 = -*p_x;
          goto LABEL_408;
        }
        if ( v64 == 19 )
        {
          v38 = -*v63;
          goto LABEL_353;
        }
        p_x = &__x;
        if ( (unsigned int)luaV_tonumber_(v63, &__x) )
          goto LABEL_389;
        v170 = (_QWORD *)a1;
        v171 = v63;
        v172 = v63;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 18;
LABEL_420:
        luaT_trybinTM(v170, v171, v172, v173, v174);
LABEL_421:
        v7 = *(_QWORD *)(v4 + 32);
        continue;
      case 0x1AuLL:
        v135 = v7 + ((v9 >> 19) & 0x1FF0);
        if ( *(_DWORD *)(v135 + 8) == 19 )
        {
          v136 = (long double *)(v7 + ((v9 >> 19) & 0x1FF0));
LABEL_326:
          v38 = ~*(_QWORD *)v136;
          goto LABEL_353;
        }
        v136 = &__x;
        if ( luaV_tointeger((double *)v135, &__x, 0) )
          goto LABEL_326;
        v170 = (_QWORD *)a1;
        v171 = (__int64 *)v135;
        v172 = (_DWORD *)v135;
        v173 = (_OWORD *)(v7 + 16 * v2);
        v174 = 19;
        goto LABEL_420;
      case 0x1BuLL:
        v16 = (_DWORD *)(v7 + ((v9 >> 19) & 0x1FF0));
        v17 = v16[2];
        if ( v17 )
          v18 = v17 == 1 && *v16 == 0;
        else
          v18 = 1;
        *(_DWORD *)v1 = v18;
        *(_DWORD *)(v1 + 8) = 1;
        continue;
      case 0x1CuLL:
        luaV_objlen((_QWORD *)a1, v7 + 16LL * (unsigned __int8)(v9 >> 6), (_DWORD *)(v7 + ((v9 >> 19) & 0x1FF0)));
        goto LABEL_421;
      case 0x1DuLL:
        v1 = v9 >> 23;
        v129 = (v9 >> 14) & 0x1FF;
        *(_QWORD *)(a1 + 16) = v7 + 16 * v129 + 16;
        luaV_concat(a1, v129 - (v9 >> 23) + 1);
        v130 = *(_QWORD *)(v4 + 32);
        v131 = (_OWORD *)(v130 + 16 * v2);
        v132 = (_OWORD *)(v130 + 16 * (v9 >> 23));
        *v131 = *v132;
        if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) <= 0 )
        {
          v134 = *(_QWORD *)(v4 + 8);
        }
        else
        {
          v133 = v131 + 1;
          if ( (unsigned int)v2 >= (unsigned int)v1 )
            v132 = v133;
          *(_QWORD *)(a1 + 16) = v132;
          luaC_step(a1);
          v134 = *(_QWORD *)(v4 + 8);
          *(_QWORD *)(a1 + 16) = v134;
        }
        v7 = *(_QWORD *)(v4 + 32);
        *(_QWORD *)(a1 + 16) = v134;
        continue;
      case 0x1EuLL:
        if ( (_DWORD)v2 )
          luaF_close(a1, *(_QWORD *)(v4 + 32) + 16 * v2 - 16);
        goto LABEL_439;
      case 0x1FuLL:
        if ( (v9 & 0x80000000) == 0LL )
          v78 = v7 + 16 * (v9 >> 23);
        else
          v78 = v6 + 16LL * (unsigned __int8)(v9 >> 23);
        if ( (v9 & 0x400000) != 0 )
          v79 = v6;
        else
          v79 = v7;
        v41 = luaV_equalobj(a1, v78, v79 + 16LL * (unsigned __int8)(v9 >> 14));
        goto LABEL_221;
      case 0x20uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v107 = (_DWORD *)(v7 + 16 * (v9 >> 23));
        else
          v107 = (_DWORD *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v108 = v6;
        else
          v108 = v7;
        v41 = luaV_lessthan(a1, v107, (_DWORD *)(v108 + 16LL * (unsigned __int8)(v9 >> 14)));
        goto LABEL_221;
      case 0x21uLL:
        if ( (v9 & 0x80000000) == 0LL )
          v39 = (_DWORD *)(v7 + 16 * (v9 >> 23));
        else
          v39 = (_DWORD *)(v6 + 16LL * (unsigned __int8)(v9 >> 23));
        if ( (v9 & 0x400000) != 0 )
          v40 = v6;
        else
          v40 = v7;
        v41 = luaV_lessequal(a1, v39, (_DWORD *)(v40 + 16LL * (unsigned __int8)(v9 >> 14)));
LABEL_221:
        v109 = *(unsigned int **)(v4 + 40);
        if ( v41 == (_DWORD)v2 )
        {
          v110 = *v109;
          if ( (unsigned __int8)(v110 >> 6) )
          {
            luaF_close(a1, *(_QWORD *)(v4 + 32) + 16LL * (unsigned __int8)(v110 >> 6) - 16);
            v109 = *(unsigned int **)(v4 + 40);
          }
          v111 = (__int64)v109 + ((v110 >> 12) & 0xFFFFC) - 524280;
        }
        else
        {
          v111 = (__int64)(v109 + 1);
        }
        *(_QWORD *)(v4 + 40) = v111;
        goto LABEL_421;
      case 0x22uLL:
        v19 = *(_DWORD *)(v1 + 8);
        if ( (v9 & 0x7FC000) != 0 )
        {
          if ( v19 && (v19 != 1 || *(_DWORD *)v1) )
            goto LABEL_359;
          goto LABEL_125;
        }
        if ( v19 && (v19 != 1 || *(_DWORD *)v1) )
          goto LABEL_125;
        goto LABEL_359;
      case 0x23uLL:
        v14 = (_DWORD *)(v7 + ((v9 >> 19) & 0x1FF0));
        v15 = v14[2];
        if ( (v9 & 0x7FC000) != 0 )
        {
          if ( !v15 || v15 == 1 && !*v14 )
            goto LABEL_125;
        }
        else if ( v15 && (v15 != 1 || *v14) )
        {
LABEL_125:
          v74 = *(_QWORD *)(v4 + 40) + 4LL;
          goto LABEL_442;
        }
        *(_OWORD *)v1 = *(_OWORD *)v14;
LABEL_359:
        v168 = *(unsigned int **)(v4 + 40);
        v1 = *v168;
        if ( (unsigned __int8)(v1 >> 6) )
        {
          luaF_close(a1, *(_QWORD *)(v4 + 32) + 16LL * (unsigned __int8)(v1 >> 6) - 16);
          v168 = *(unsigned int **)(v4 + 40);
        }
        v140 = (v1 >> 12) & 0xFFFFC;
        v169 = -65528;
        goto LABEL_440;
      case 0x24uLL:
        if ( (unsigned int)v9 >= 0x800000 )
          *(_QWORD *)(a1 + 16) = v1 + ((v9 >> 19) & 0x1FF0);
        if ( !(unsigned int)luaD_precall(a1, (char *)v1, (((unsigned int)v9 >> 14) & 0x1FF) - 1) )
        {
          v4 = *(_QWORD *)(a1 + 32);
          *(_BYTE *)(v4 + 66) |= 8u;
          goto LABEL_2;
        }
        if ( (((unsigned int)v9 >> 14) & 0x1FF) != 0 )
          goto LABEL_282;
        goto LABEL_421;
      case 0x25uLL:
        if ( (unsigned int)v9 >= 0x800000 )
          *(_QWORD *)(a1 + 16) = v1 + ((v9 >> 19) & 0x1FF0);
        if ( (unsigned int)luaD_precall(a1, (char *)(v7 + 16LL * (unsigned __int8)(v9 >> 6)), -1) )
          goto LABEL_421;
        v187 = *(unsigned __int64 **)(a1 + 32);
        v4 = v187[2];
        v1 = *v187;
        v188 = *(__int64 **)v4;
        v189 = v187[4];
        v190 = *(unsigned __int8 *)(*(_QWORD *)(*(_QWORD *)*v187 + 24LL) + 10LL);
        if ( *(int *)(*(_QWORD *)(v198 + 24) + 32LL) >= 1 )
          luaF_close(a1, *(_QWORD *)(v4 + 32));
        v191 = v189 + 16 * v190;
        if ( v1 < v191 )
        {
          v192 = v188;
          v193 = (__int128 *)v1;
          do
          {
            v194 = *v193++;
            *(_OWORD *)v192 = v194;
            v192 += 2;
          }
          while ( (unsigned __int64)v193 < v191 );
        }
        *(_QWORD *)(v4 + 32) = (char *)v188 + v187[4] - v1;
        v195 = (char *)v188 + *(_QWORD *)(a1 + 16) - v1;
        *(_QWORD *)(a1 + 16) = v195;
        *(_QWORD *)(v4 + 8) = v195;
        *(_QWORD *)(v4 + 40) = v187[5];
        *(_BYTE *)(v4 + 66) |= 0x20u;
        *(_QWORD *)(a1 + 32) = v4;
        goto LABEL_2;
      case 0x26uLL:
        if ( *(int *)(*(_QWORD *)(v198 + 24) + 32LL) >= 1 )
          luaF_close(a1, v7);
        if ( (unsigned int)v9 >= 0x800000 )
          LODWORD(v186) = ((unsigned int)v9 >> 23) - 1;
        else
          v186 = (*(_QWORD *)(a1 + 16) - v1) >> 4;
        result = luaD_poscall(a1, (char *)(v7 + 16LL * (unsigned __int8)(v9 >> 6)), v186);
        if ( (*(_BYTE *)(v4 + 66) & 8) == 0 )
          return result;
        v4 = *(_QWORD *)(a1 + 32);
        if ( (_DWORD)result )
          *(_QWORD *)(a1 + 16) = *(_QWORD *)(v4 + 8);
        goto LABEL_2;
      case 0x27uLL:
        if ( *(_DWORD *)(v1 + 8) == 19 )
        {
          v112 = *(_QWORD *)(v1 + 32);
          v113 = *(_QWORD *)v1 + v112;
          v114 = *(_QWORD *)(v1 + 16);
          if ( v112 < 1 )
          {
            if ( v114 > v113 )
              continue;
          }
          else if ( v113 > v114 )
          {
            continue;
          }
          *(_QWORD *)(v4 + 40) = *(_QWORD *)(v4 + 40) - 524284LL + ((v9 >> 12) & 0xFFFFC);
          *(_QWORD *)v1 = v113;
          *(_QWORD *)(v1 + 48) = v113;
          *(_DWORD *)(v1 + 56) = 19;
        }
        else
        {
          v152 = *(double *)(v1 + 32);
          v153 = v152 + *(double *)v1;
          v154 = *(double *)(v1 + 16);
          if ( v152 <= 0.0 )
          {
            if ( v154 > v153 )
              continue;
          }
          else if ( v153 > v154 )
          {
            continue;
          }
          *(_QWORD *)(v4 + 40) = *(_QWORD *)(v4 + 40) - 524284LL + ((v9 >> 12) & 0xFFFFC);
          *(double *)v1 = v153;
          *(double *)(v1 + 48) = v153;
          *(_DWORD *)(v1 + 56) = 3;
        }
        continue;
      case 0x28uLL:
        v83 = (__int64 *)(v1 + 16);
        if ( *(_DWORD *)(v1 + 8) != 19 || *(_DWORD *)(v1 + 40) != 19 )
          goto LABEL_428;
        v2 = *(_QWORD *)(v1 + 32);
        if ( v2 >= 0 )
          v84 = 1;
        else
          v84 = 2;
        if ( luaV_tointeger((double *)(v1 + 16), &v202, v84) )
        {
          v85 = v202;
          goto LABEL_155;
        }
        if ( *(_DWORD *)(v1 + 24) == 3 )
        {
          v182 = (double *)(v1 + 16);
LABEL_425:
          if ( *v182 <= 0.0 )
          {
            v85 = 0x8000000000000000LL;
            v202 = 0x8000000000000000LL;
            if ( (v2 & 0x8000000000000000LL) == 0 )
              goto LABEL_444;
          }
          else
          {
            v85 = 0x7FFFFFFFFFFFFFFFLL;
            v202 = 0x7FFFFFFFFFFFFFFFLL;
            if ( v2 < 0 )
            {
LABEL_444:
              v86 = 0;
              goto LABEL_156;
            }
          }
LABEL_155:
          v86 = *(_QWORD *)v1;
LABEL_156:
          *(_QWORD *)(v1 + 16) = v85;
          *(_DWORD *)(v1 + 24) = 19;
          *(_QWORD *)v1 = v86 - *(_QWORD *)(v1 + 32);
          *(_DWORD *)(v1 + 8) = 19;
          goto LABEL_439;
        }
        v182 = &__x;
        if ( (unsigned int)luaV_tonumber_((_DWORD *)(v1 + 16), &__x) )
          goto LABEL_425;
LABEL_428:
        if ( *(_DWORD *)(v1 + 24) == 3 )
        {
          v183 = *v83;
          v201 = *v83;
LABEL_432:
          *(_QWORD *)(v1 + 16) = v183;
          *(_DWORD *)(v1 + 24) = 3;
          if ( *(_DWORD *)(v1 + 40) == 3 )
          {
            v184 = *(double *)(v1 + 32);
            v200 = v184;
          }
          else
          {
            if ( !(unsigned int)luaV_tonumber_((_DWORD *)(v1 + 32), &v200) )
            {
              v197 = luaG_runerror(a1, "'for' step must be a number", v198);
              return luaZ_fill(v197);
            }
            v184 = v200;
          }
          *(double *)(v1 + 32) = v184;
          *(_DWORD *)(v1 + 40) = 3;
          v185 = (double *)(v7 + 16LL * (unsigned __int8)(v9 >> 6));
          if ( *(_DWORD *)(v1 + 8) != 3 )
          {
            v185 = &__x;
            if ( !(unsigned int)luaV_tonumber_((_DWORD *)(v7 + 16LL * (unsigned __int8)(v9 >> 6)), &__x) )
            {
              v197 = luaG_runerror(a1, "'for' initial value must be a number", v198);
              return luaZ_fill(v197);
            }
          }
          *(double *)v1 = *v185 - v200;
          *(_DWORD *)(v1 + 8) = 3;
LABEL_439:
          v168 = *(unsigned int **)(v4 + 40);
          v140 = (v9 >> 12) & 0xFFFFC;
          v169 = -65532;
LABEL_440:
          v139 = (__int64)v168 + (v169 & 0xFFFFFFFF0000FFFFLL | 0xFFF80000);
LABEL_441:
          v74 = v139 + v140;
LABEL_442:
          *(_QWORD *)(v4 + 40) = v74;
          continue;
        }
        if ( (unsigned int)luaV_tonumber_((_DWORD *)(v1 + 16), (double *)&v201) )
        {
          v183 = v201;
          goto LABEL_432;
        }
        v197 = luaG_runerror(a1, "'for' limit must be a number", v198);
        return luaZ_fill(v197);
      case 0x29uLL:
        v137 = *(_OWORD *)(v1 + 32);
        *(_OWORD *)(v1 + 64) = *(_OWORD *)(v1 + 16);
        *(_OWORD *)(v1 + 80) = v137;
        *(_OWORD *)(v1 + 48) = *(_OWORD *)v1;
        *(_QWORD *)(a1 + 16) = v1 + 96;
        luaD_call(a1, (char *)(v1 + 48), ((unsigned int)v9 >> 14) & 0x1FF, 1);
        v7 = *(_QWORD *)(v4 + 32);
        *(_QWORD *)(a1 + 16) = *(_QWORD *)(v4 + 8);
        v138 = *(unsigned int **)(v4 + 40);
        *(_QWORD *)(v4 + 40) = v138 + 1;
        v9 = *v138;
        v1 = v7 + 16LL * (unsigned __int8)(v9 >> 6);
        goto LABEL_270;
      case 0x2AuLL:
LABEL_270:
        if ( !*(_DWORD *)(v1 + 24) )
          continue;
        *(_OWORD *)v1 = *(_OWORD *)(v1 + 16);
        v139 = *(_QWORD *)(v4 + 40) + 4LL * ((unsigned int)v9 >> 14);
        v140 = -524284;
        goto LABEL_441;
      case 0x2BuLL:
        v20 = (unsigned int)v9 >> 23;
        if ( !((unsigned int)v9 >> 23) )
          v20 = ((*(_QWORD *)(a1 + 16) - v1) >> 4) - 1;
        v21 = ((unsigned int)v9 >> 14) & 0x1FF;
        if ( !v21 )
        {
          v22 = *(_DWORD **)(v4 + 40);
          *(_QWORD *)(v4 + 40) = v22 + 1;
          v21 = *v22 >> 6;
        }
        v1 = *(_QWORD *)v1;
        v23 = 50 * v21;
        v24 = v20 + 50 * v21 - 50;
        if ( v24 > *(_DWORD *)(v1 + 12) )
          luaH_resizearray(a1, v1, v24);
        if ( (int)v20 >= 1 )
        {
          v25 = v20;
          v26 = (__n128 *)(v7 + 16 * v2 + 16LL * v20);
          v27 = v23 - 50;
          do
          {
            luaH_setint(a1, v1, (unsigned int)(v27 + v25), v26);
            if ( (v26->n128_u8[8] & 0x40) != 0
              && (*(_BYTE *)(v1 + 9) & 4) != 0
              && (*(_BYTE *)(v26->n128_u64[0] + 9) & 3) != 0 )
            {
              luaC_barrierback_(a1, v1);
            }
            --v26;
          }
          while ( v25-- > 1 );
        }
        *(_QWORD *)(a1 + 16) = *(_QWORD *)(v4 + 8);
        continue;
      case 0x2CuLL:
        v2 = *(_QWORD *)(*(_QWORD *)(*(_QWORD *)(v198 + 24) + 64LL) + ((v9 >> 11) & 0x1FFFF8));
        v42 = *(unsigned int *)(v2 + 16);
        v44 = *(_QWORD *)(v2 + 88);
        v43 = *(_QWORD *)(v2 + 96);
        if ( !v43 )
          goto LABEL_272;
        if ( (int)v42 < 1 )
          goto LABEL_81;
        v45 = (_QWORD **)(v43 + 32);
        v46 = (unsigned __int8 *)(v44 + 9);
        v47 = *(unsigned int *)(v2 + 16);
        while ( 1 )
        {
          v48 = *v46;
          v49 = *(v46 - 1) ? v7 + 16 * v48 : **(_QWORD **)(v199 + 8 * v48);
          if ( **v45 != v49 )
            break;
          v46 += 16;
          ++v45;
          if ( !--v47 )
          {
LABEL_81:
            *(_QWORD *)v1 = v43;
            *(_DWORD *)(v1 + 8) = 70;
            goto LABEL_280;
          }
        }
LABEL_272:
        v141 = luaF_newLclosure(a1, *(_DWORD *)(v2 + 16));
        v142 = v141;
        *(_QWORD *)(v141 + 24) = v2;
        *(_QWORD *)v1 = v141;
        *(_DWORD *)(v1 + 8) = 70;
        if ( (int)v42 >= 1 )
        {
          v143 = (__int64 *)(v141 + 32);
          v144 = (unsigned __int8 *)(v44 + 9);
          do
          {
            v145 = *v144;
            if ( *(v144 - 1) )
              v146 = luaF_findupval((_QWORD *)a1, v7 + 16 * v145);
            else
              v146 = *(_QWORD *)(v199 + 8 * v145);
            v144 += 16;
            *v143++ = v146;
            ++*(_QWORD *)(v146 + 8);
            --v42;
          }
          while ( v42 );
        }
        if ( (*(_BYTE *)(v2 + 9) & 4) == 0 )
          *(_QWORD *)(v2 + 96) = v142;
LABEL_280:
        if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
        {
LABEL_281:
          *(_QWORD *)(a1 + 16) = v1 + 16;
          luaC_step(a1);
LABEL_282:
          *(_QWORD *)(a1 + 16) = *(_QWORD *)(v4 + 8);
        }
        goto LABEL_421;
      case 0x2DuLL:
        v115 = (v7 - *(_QWORD *)v4) >> 4;
        v116 = ~*(unsigned __int8 *)(*(_QWORD *)(v198 + 24) + 10LL);
        v117 = v115 + v116;
        if ( (unsigned int)v9 >> 23 )
        {
          v118 = ((unsigned int)v9 >> 23) - 1;
        }
        else
        {
          if ( v117 >= (__int64)(*(_QWORD *)(a1 + 48) - *(_QWORD *)(a1 + 16)) >> 4 )
            luaD_growstack(a1, v115 + v116);
          v7 = *(_QWORD *)(v4 + 32);
          v1 = v7 + 16 * v2;
          *(_QWORD *)(a1 + 16) = v1 + 16LL * v117;
          v118 = v117;
        }
        if ( v118 >= 1 )
        {
          v155 = 0;
          v156 = (_DWORD *)(v1 + 8);
          v157 = -16LL * v117;
          do
          {
            if ( v155 >= v117 )
              *v156 = 0;
            else
              *(_OWORD *)(v156 - 2) = *(_OWORD *)(v7 + v157);
            ++v155;
            v156 += 4;
            v157 += 16;
          }
          while ( v118 != v155 );
        }
        continue;
      default:
        v2 = v13;
        v1 = v12;
        continue;
    }
  }
}
