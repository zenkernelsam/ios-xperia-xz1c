// _ZSTD_compressBlock_lazy2_row @ 0x1004fbf7c
unsigned __int64 __fastcall ZSTD_compressBlock_lazy2_row(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        char *a4,
        __int64 a5)
{
  char *v5; // x23
  __int64 v6; // x25
  unsigned __int64 v7; // x13
  __int64 v8; // x4
  __int64 v9; // x9
  unsigned int v10; // w8
  int v11; // w19
  unsigned int v12; // w22
  unsigned int v13; // w8
  unsigned int v14; // w3
  unsigned int v15; // w7
  char *v16; // x26
  int v17; // w10
  unsigned int v18; // w8
  int v19; // w12
  __int64 v20; // x8
  unsigned int v22; // w20
  unsigned int v23; // w21
  __int64 v24; // x24
  int v25; // w10
  int v26; // w10
  int v27; // w9
  __int64 v28; // x9
  __int64 v29; // x10
  __int64 v30; // x11
  int v31; // w14
  __int64 v32; // x12
  char v33; // w13
  char v34; // w14
  unsigned __int64 v35; // x16
  unsigned __int64 v36; // x16
  __int64 v37; // x17
  unsigned __int64 v49; // x20
  unsigned __int64 v50; // x19
  char *v51; // x22
  char *v52; // x8
  char *v53; // x10
  __int64 v54; // x11
  _DWORD *v55; // x9
  __int64 v56; // x12
  __int64 v57; // t1
  __int64 v58; // x13
  __int64 v59; // t1
  unsigned __int64 v60; // x8
  unsigned __int64 v61; // x0
  unsigned __int64 v62; // x21
  unsigned __int64 v63; // x8
  __int64 v64; // x28
  char *v65; // x25
  unsigned __int64 v66; // x19
  unsigned __int64 v67; // x27
  int v68; // w13
  unsigned int v69; // w14
  char *v70; // x8
  char *v71; // x10
  unsigned __int16 *v72; // x9
  __int64 v73; // x11
  __int64 v74; // t1
  __int64 v75; // x12
  __int64 v76; // t1
  unsigned __int64 v77; // x8
  unsigned __int64 v78; // x8
  unsigned __int64 v79; // x0
  int v80; // w13
  unsigned int v81; // w14
  char *v82; // x8
  char *v83; // x10
  unsigned __int16 *v84; // x9
  __int64 v85; // x11
  __int64 v86; // t1
  __int64 v87; // x12
  __int64 v88; // t1
  unsigned __int64 v89; // x8
  unsigned __int64 v90; // x8
  unsigned __int64 v91; // x0
  __int64 v92; // x28
  __int64 v93; // x26
  unsigned __int64 v94; // x9
  char *v95; // x8
  unsigned int v96; // w22
  int v97; // t1
  char *v98; // x10
  __int64 v99; // x21
  _OWORD *v100; // x0
  __int64 v101; // x8
  unsigned __int64 v102; // x9
  __int64 v103; // x9
  unsigned __int64 v104; // x8
  _OWORD *v105; // x9
  __int128 *v106; // x10
  __int128 v107; // t1
  __int64 v108; // x8
  int v109; // w10
  int v110; // w10
  int v111; // w9
  __int64 v112; // x9
  __int64 v113; // x10
  __int64 v114; // x11
  int v115; // w14
  __int64 v116; // x12
  char v117; // w13
  char v118; // w14
  unsigned __int64 v119; // x15
  unsigned __int64 v120; // x15
  __int64 v121; // x16
  __int64 v130; // x8
  __int64 v131; // x19
  char *v132; // x8
  char *v133; // x10
  __int64 v134; // x11
  unsigned __int16 *v135; // x9
  __int64 v136; // x12
  __int64 v137; // t1
  __int64 v138; // x13
  __int64 v139; // t1
  unsigned __int64 v140; // x21
  _OWORD *v141; // x0
  __int64 v142; // x8
  unsigned __int64 v143; // x10
  unsigned __int64 v144; // x10
  unsigned int v145; // w8
  unsigned int v146; // w9
  bool v147; // cc
  unsigned int v149; // [xsp+4h] [xbp-DCh]
  unsigned int v150; // [xsp+8h] [xbp-D8h]
  unsigned int v151; // [xsp+Ch] [xbp-D4h]
  unsigned int *v152; // [xsp+10h] [xbp-D0h]
  unsigned __int64 v153; // [xsp+18h] [xbp-C8h]
  __int64 v154; // [xsp+20h] [xbp-C0h]
  unsigned int v155; // [xsp+2Ch] [xbp-B4h]
  __int64 v156; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v158; // [xsp+40h] [xbp-A0h]
  unsigned int v159; // [xsp+4Ch] [xbp-94h]
  unsigned __int64 v160; // [xsp+58h] [xbp-88h]
  unsigned __int64 v161; // [xsp+60h] [xbp-80h]
  __int64 v162; // [xsp+68h] [xbp-78h]
  int v163; // [xsp+70h] [xbp-70h]
  unsigned int v164; // [xsp+74h] [xbp-6Ch]
  unsigned __int64 v165; // [xsp+78h] [xbp-68h]
  unsigned __int64 v166; // [xsp+80h] [xbp-60h]
  __int64 v167; // [xsp+88h] [xbp-58h] BYREF

  v5 = a4;
  v6 = a1;
  v165 = (unsigned __int64)&a4[a5];
  v7 = (unsigned __int64)&a4[a5 - 16];
  v8 = *(_QWORD *)(a1 + 8);
  v9 = *(unsigned int *)(a1 + 24);
  v10 = *(_DWORD *)(a1 + 272);
  if ( v10 >= 6 )
    v10 = 6;
  if ( v10 <= 4 )
    v11 = 4;
  else
    v11 = v10;
  v12 = *(_DWORD *)(a1 + 268);
  if ( v12 >= 6 )
    v13 = 6;
  else
    v13 = *(_DWORD *)(a1 + 268);
  if ( v13 <= 4 )
    v13 = 4;
  v164 = v13;
  v14 = *a3;
  v15 = a3[1];
  v153 = v8 + v9;
  if ( (_DWORD)v5 == (_DWORD)v8 + (_DWORD)v9 )
    v16 = v5 + 1;
  else
    v16 = v5;
  v17 = (_DWORD)v16 - v8;
  v18 = 1 << *(_DWORD *)(a1 + 256);
  v19 = (_DWORD)v16 - v8 - v18;
  v147 = (int)v16 - (int)v8 - (int)v9 > v18;
  v20 = *(unsigned int *)(a1 + 44);
  if ( v147 && *(_DWORD *)(a1 + 40) == 0 )
    LODWORD(v9) = v19;
  v22 = v17 - v9;
  if ( v15 <= v17 - (int)v9 )
    v23 = a3[1];
  else
    v23 = 0;
  if ( v14 <= v22 )
    v24 = v14;
  else
    v24 = 0;
  *(_DWORD *)(a1 + 300) = 0;
  v25 = v7 - (v8 + v20);
  if ( (unsigned int)(v25 + 1) < 8 )
    v26 = v25 + 1;
  else
    v26 = 8;
  v166 = v7;
  if ( v7 >= v8 + v20 )
    v27 = v26;
  else
    v27 = 0;
  v28 = (unsigned int)(v27 + v20);
  if ( (unsigned int)v20 < (unsigned int)v28 )
  {
    v29 = *(_QWORD *)(a1 + 112);
    v30 = *(_QWORD *)(a1 + 56);
    v31 = *(_DWORD *)(a1 + 52);
    v32 = *(_QWORD *)(a1 + 96);
    v33 = 56 - v31;
    v34 = 24 - v31;
    do
    {
      if ( v11 == 5 )
      {
        v35 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v8 + v20);
      }
      else
      {
        if ( v11 != 6 )
        {
          LODWORD(v36) = ((-1640531535 * *(_DWORD *)(v8 + v20)) ^ (unsigned int)v32) >> v34;
          goto LABEL_39;
        }
        v35 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v8 + v20);
      }
      v36 = (v35 ^ v32) >> v33;
LABEL_39:
      v37 = (unsigned int)v36 >> 8 << v164;
      _X0 = v29 + 4LL * (unsigned int)v37;
      __asm { PRFM            #0, [X0] }
      if ( v12 > 4 )
      {
        __asm { PRFM            #0, [X0,#0x40] }
        _X17 = v30 + v37;
        __asm { PRFM            #0, [X17] }
        if ( v12 != 5 )
          __asm { PRFM            #0, [X17,#0x20] }
      }
      else
      {
        _X17 = v30 + v37;
        __asm { PRFM            #0, [X17] }
      }
      *(_DWORD *)(v6 + 64 + 4 * (v20++ & 7)) = v36;
    }
    while ( v28 != v20 );
  }
  if ( (unsigned __int64)v16 >= v166 )
    goto LABEL_268;
  v149 = v22;
  v150 = v15;
  v163 = v11;
  v156 = v8;
  v151 = v14;
  v152 = a3;
  v49 = v165 - 7;
  v160 = v165 - 1;
  v161 = v165 - 3;
  v154 = v6 + 64;
  v158 = v165 - 32;
  v162 = v6;
  v155 = v12;
  do
  {
    v50 = 0;
    v51 = v16 + 1;
    if ( !(_DWORD)v24 || *(_DWORD *)&v51[-(unsigned int)v24] != *(_DWORD *)(v16 + 1) )
      goto LABEL_67;
    v52 = v16 + 5;
    v53 = &v16[-(unsigned int)v24 + 5];
    if ( v49 <= (unsigned __int64)(v16 + 5) )
    {
      v55 = v16 + 5;
LABEL_55:
      if ( (unsigned __int64)v55 < v161 && *(_DWORD *)v53 == *v55 )
      {
        v53 += 4;
        ++v55;
      }
      if ( (unsigned __int64)v55 < v160 && *(unsigned __int16 *)v53 == *(unsigned __int16 *)v55 )
      {
        v53 += 2;
        v55 = (_DWORD *)((char *)v55 + 2);
      }
      if ( (unsigned __int64)v55 < v165 && *v53 == *(_BYTE *)v55 )
        v55 = (_DWORD *)((char *)v55 + 1);
      v60 = (char *)v55 - v52;
      goto LABEL_66;
    }
    if ( *(_QWORD *)v53 == *(_QWORD *)v52 )
    {
      v54 = 0;
      v55 = v16 + 13;
      v53 = &v16[-(unsigned int)v24 + 13];
      while ( (unsigned __int64)v55 < v49 )
      {
        v57 = *(_QWORD *)v53;
        v53 += 8;
        v56 = v57;
        v59 = *(_QWORD *)v55;
        v55 += 2;
        v58 = v59;
        v54 += 8;
        if ( v56 != v59 )
        {
          v60 = v54 + (__clz(__rbit64(v58 ^ v56)) >> 3);
          goto LABEL_66;
        }
      }
      goto LABEL_55;
    }
    v60 = __clz(__rbit64(*(_QWORD *)v52 ^ *(_QWORD *)v53)) >> 3;
LABEL_66:
    v50 = v60 + 4;
LABEL_67:
    v167 = 999999999;
    v159 = v23;
    if ( v163 == 6 )
    {
      if ( v164 == 6 )
      {
        v61 = sub_1005062BC(v6, v16, v165, &v167);
      }
      else if ( v164 == 5 )
      {
        v61 = sub_100505D6C(v6, v16, v165, &v167);
      }
      else
      {
        v61 = sub_100505834(v6, v16, v165, &v167);
      }
    }
    else if ( v163 == 5 )
    {
      if ( v164 == 6 )
      {
        v61 = sub_1005052D8(v6, v16, v165, &v167);
      }
      else if ( v164 == 5 )
      {
        v61 = sub_100504D88(v6, v16, v165, &v167);
      }
      else
      {
        v61 = sub_100504850(v6, v16, v165, &v167);
      }
    }
    else if ( v164 == 6 )
    {
      v61 = sub_1005042F8(v6, v16, v165, &v167);
    }
    else if ( v164 == 5 )
    {
      v61 = sub_100503DAC(v6, v16, v165, &v167);
    }
    else
    {
      v61 = sub_100503878(v6, v16, v165, &v167);
    }
    if ( v61 <= v50 )
      v62 = v50;
    else
      v62 = v61;
    if ( v62 < 4 )
    {
      v63 = v16 - v5;
      v16 += ((unsigned __int64)(v16 - v5) >> 8) + 1;
      *(_DWORD *)(v6 + 300) = v63 > 0x7FF;
      v23 = v159;
      continue;
    }
    if ( v61 <= v50 )
      v64 = 1;
    else
      v64 = v167;
    if ( v61 > v50 )
      v51 = v16;
    v65 = v51;
    v66 = v64;
    v67 = v62;
    if ( (unsigned __int64)v16 < v166 )
    {
      do
      {
        v65 = v16 + 1;
        if ( !v64 )
        {
          v68 = v163;
          v69 = v164;
          goto LABEL_120;
        }
        v68 = v163;
        v69 = v164;
        if ( !(_DWORD)v24 || *(_DWORD *)v65 != *(_DWORD *)&v65[-(unsigned int)v24] )
          goto LABEL_120;
        v70 = v16 + 5;
        v71 = &v16[-(unsigned int)v24 + 5];
        if ( v49 <= (unsigned __int64)(v16 + 5) )
        {
          v72 = (unsigned __int16 *)(v16 + 5);
        }
        else
        {
          if ( *(_QWORD *)v71 != *(_QWORD *)v70 )
          {
            v77 = __clz(__rbit64(*(_QWORD *)v70 ^ *(_QWORD *)v71)) >> 3;
LABEL_118:
            v78 = v77 + 4;
            if ( 3 * (int)v78 > (int)(3 * v62 + __clz(v64) - 30) )
            {
              v51 = v16 + 1;
              v64 = 1;
              v62 = v78;
            }
            goto LABEL_120;
          }
          v72 = (unsigned __int16 *)(v16 + 13);
          v71 = &v16[-(unsigned int)v24 + 13];
          while ( (unsigned __int64)v72 < v49 )
          {
            v74 = *(_QWORD *)v71;
            v71 += 8;
            v73 = v74;
            v76 = *(_QWORD *)v72;
            v72 += 4;
            v75 = v76;
            if ( v73 != v76 )
            {
              v72 = (unsigned __int16 *)((char *)v72 + (__clz(__rbit64(v75 ^ v73)) >> 3) - 8);
              goto LABEL_115;
            }
          }
        }
        if ( (unsigned __int64)v72 < v161 && *(_DWORD *)v71 == *(_DWORD *)v72 )
        {
          v72 += 2;
          v71 += 4;
        }
        if ( (unsigned __int64)v72 < v160 && *(unsigned __int16 *)v71 == *v72 )
        {
          ++v72;
          v71 += 2;
        }
        if ( (unsigned __int64)v72 < v165 && *v71 == *(_BYTE *)v72 )
          v72 = (unsigned __int16 *)((char *)v72 + 1);
LABEL_115:
        v77 = (char *)v72 - v70;
        if ( v77 <= 0xFFFFFFFFFFFFFFFBLL )
          goto LABEL_118;
LABEL_120:
        v167 = 999999999;
        if ( v68 == 6 )
        {
          if ( v69 == 6 )
          {
            v79 = sub_1005062BC(v162, v16 + 1, v165, &v167);
          }
          else if ( v69 == 5 )
          {
            v79 = sub_100505D6C(v162, v16 + 1, v165, &v167);
          }
          else
          {
            v79 = sub_100505834(v162, v16 + 1, v165, &v167);
          }
        }
        else if ( v68 == 5 )
        {
          if ( v69 == 6 )
          {
            v79 = sub_1005052D8(v162, v16 + 1, v165, &v167);
          }
          else if ( v69 == 5 )
          {
            v79 = sub_100504D88(v162, v16 + 1, v165, &v167);
          }
          else
          {
            v79 = sub_100504850(v162, v16 + 1, v165, &v167);
          }
        }
        else if ( v69 == 6 )
        {
          v79 = sub_1005042F8(v162, v16 + 1, v165, &v167);
        }
        else if ( v69 == 5 )
        {
          v79 = sub_100503DAC(v162, v16 + 1, v165, &v167);
        }
        else
        {
          v79 = sub_100503878(v162, v16 + 1, v165, &v167);
        }
        v67 = v79;
        if ( v79 >= 4 )
        {
          v66 = v167;
          if ( (int)(__clz(v167) + 4 * v79 - 31) > (int)(__clz(v64) + 4 * v62 - 27) )
            goto LABEL_184;
        }
        if ( (unsigned __int64)v65 >= v166 )
          goto LABEL_186;
        v65 = v16 + 2;
        if ( !v64 )
        {
          v80 = v163;
          v81 = v164;
          goto LABEL_165;
        }
        v80 = v163;
        v81 = v164;
        if ( !(_DWORD)v24 || *(_DWORD *)v65 != *(_DWORD *)&v65[-(unsigned int)v24] )
          goto LABEL_165;
        v82 = v16 + 6;
        v83 = &v16[-(unsigned int)v24 + 6];
        if ( v49 <= (unsigned __int64)(v16 + 6) )
        {
          v84 = (unsigned __int16 *)(v16 + 6);
        }
        else
        {
          if ( *(_QWORD *)v83 != *(_QWORD *)v82 )
          {
            v89 = __clz(__rbit64(*(_QWORD *)v82 ^ *(_QWORD *)v83)) >> 3;
LABEL_163:
            v90 = v89 + 4;
            if ( (int)(__clz(v64) + 4 * v62 - 30) < 4 * (int)v90 )
            {
              v51 = v16 + 2;
              v64 = 1;
              v62 = v90;
            }
            goto LABEL_165;
          }
          v84 = (unsigned __int16 *)(v16 + 14);
          v83 = &v16[-(unsigned int)v24 + 14];
          while ( (unsigned __int64)v84 < v49 )
          {
            v86 = *(_QWORD *)v83;
            v83 += 8;
            v85 = v86;
            v88 = *(_QWORD *)v84;
            v84 += 4;
            v87 = v88;
            if ( v85 != v88 )
            {
              v84 = (unsigned __int16 *)((char *)v84 + (__clz(__rbit64(v87 ^ v85)) >> 3) - 8);
              goto LABEL_160;
            }
          }
        }
        if ( (unsigned __int64)v84 < v161 && *(_DWORD *)v83 == *(_DWORD *)v84 )
        {
          v84 += 2;
          v83 += 4;
        }
        if ( (unsigned __int64)v84 < v160 && *(unsigned __int16 *)v83 == *v84 )
        {
          ++v84;
          v83 += 2;
        }
        if ( (unsigned __int64)v84 < v165 && *v83 == *(_BYTE *)v84 )
          v84 = (unsigned __int16 *)((char *)v84 + 1);
LABEL_160:
        v89 = (char *)v84 - v82;
        if ( v89 <= 0xFFFFFFFFFFFFFFFBLL )
          goto LABEL_163;
LABEL_165:
        v167 = 999999999;
        if ( v80 == 6 )
        {
          if ( v81 == 6 )
          {
            v91 = sub_1005062BC(v162, v16 + 2, v165, &v167);
          }
          else if ( v81 == 5 )
          {
            v91 = sub_100505D6C(v162, v16 + 2, v165, &v167);
          }
          else
          {
            v91 = sub_100505834(v162, v16 + 2, v165, &v167);
          }
        }
        else if ( v80 == 5 )
        {
          if ( v81 == 6 )
          {
            v91 = sub_1005052D8(v162, v16 + 2, v165, &v167);
          }
          else if ( v81 == 5 )
          {
            v91 = sub_100504D88(v162, v16 + 2, v165, &v167);
          }
          else
          {
            v91 = sub_100504850(v162, v16 + 2, v165, &v167);
          }
        }
        else if ( v81 == 6 )
        {
          v91 = sub_1005042F8(v162, v16 + 2, v165, &v167);
        }
        else if ( v81 == 5 )
        {
          v91 = sub_100503DAC(v162, v16 + 2, v165, &v167);
        }
        else
        {
          v91 = sub_100503878(v162, v16 + 2, v165, &v167);
        }
        v67 = v91;
        if ( v91 < 4 || (v66 = v167, (int)(__clz(v167) + 4 * v91 - 31) <= (int)(__clz(v64) + 4 * v62 - 24)) )
        {
LABEL_186:
          v65 = v51;
          v66 = v64;
          v67 = v62;
          break;
        }
LABEL_184:
        v16 = v65;
        v62 = v67;
        v64 = v66;
        v51 = v65;
      }
      while ( (unsigned __int64)v65 < v166 );
    }
    if ( v66 <= 3 )
    {
      v92 = a2;
      v96 = v155;
      v93 = v154;
    }
    else
    {
      v92 = a2;
      v93 = v154;
      if ( v65 <= v5 || (unsigned __int64)&v65[-v66 + 3] <= v153 )
      {
        v95 = v65;
        v96 = v155;
      }
      else
      {
        v94 = 2 - v66;
        v95 = v65;
        v96 = v155;
        while ( 1 )
        {
          v97 = (unsigned __int8)*--v95;
          if ( v97 != (unsigned __int8)v65[v94] )
            break;
          ++v67;
          if ( v95 > v5 )
          {
            v98 = &v65[v94];
            v65 = v95;
            if ( (unsigned __int64)v98 > v153 )
              continue;
          }
          goto LABEL_198;
        }
        v95 = v65;
      }
LABEL_198:
      v159 = v24;
      v24 = (unsigned int)(v66 - 3);
      v65 = v95;
    }
    v99 = v65 - v5;
    v100 = *(_OWORD **)(v92 + 24);
    if ( (unsigned __int64)v65 > v158 )
    {
      sub_1004DD840(v100, v5, v65);
LABEL_201:
      *(_QWORD *)(v92 + 24) += v99;
      v101 = *(_QWORD *)(v92 + 8);
      if ( (unsigned __int64)v99 >= 0x10000 )
      {
        v102 = (unsigned __int64)(v101 - *(_QWORD *)v92) >> 3;
        *(_DWORD *)(v92 + 72) = 1;
        *(_DWORD *)(v92 + 76) = v102;
      }
      goto LABEL_209;
    }
    *v100 = *(_OWORD *)v5;
    v103 = *(_QWORD *)(v92 + 24);
    if ( (unsigned __int64)v99 > 0x10 )
    {
      *(_OWORD *)(v103 + 16) = *((_OWORD *)v5 + 1);
      if ( v99 >= 33 )
      {
        v104 = v103 + v99;
        v105 = (_OWORD *)(v103 + 32);
        v106 = (__int128 *)(v5 + 48);
        do
        {
          *v105 = *(v106 - 1);
          v107 = *v106;
          v106 += 2;
          v105[1] = v107;
          v105 += 2;
        }
        while ( (unsigned __int64)v105 < v104 );
      }
      goto LABEL_201;
    }
    *(_QWORD *)(v92 + 24) = v103 + v99;
    v101 = *(_QWORD *)(v92 + 8);
LABEL_209:
    *(_WORD *)(v101 + 4) = v99;
    *(_DWORD *)v101 = v66;
    if ( v67 - 3 >= 0x10000 )
    {
      v144 = (unsigned __int64)(v101 - *(_QWORD *)v92) >> 3;
      *(_DWORD *)(v92 + 72) = 2;
      *(_DWORD *)(v92 + 76) = v144;
    }
    *(_WORD *)(v101 + 6) = v67 - 3;
    *(_QWORD *)(v92 + 8) = v101 + 8;
    v23 = v159;
    if ( *(_DWORD *)(v162 + 300) )
    {
      v108 = *(unsigned int *)(v162 + 44);
      v109 = v166 - (v156 + v108);
      if ( (unsigned int)(v109 + 1) < 8 )
        v110 = v109 + 1;
      else
        v110 = 8;
      if ( v166 >= v156 + v108 )
        v111 = v110;
      else
        v111 = 0;
      v112 = (unsigned int)(v111 + v108);
      if ( (unsigned int)v108 < (unsigned int)v112 )
      {
        v113 = *(_QWORD *)(v162 + 112);
        v114 = *(_QWORD *)(v162 + 56);
        v115 = *(_DWORD *)(v162 + 52);
        v116 = *(_QWORD *)(v162 + 96);
        v117 = 56 - v115;
        v118 = 24 - v115;
        do
        {
          if ( v163 == 5 )
          {
            v119 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v156 + v108);
          }
          else
          {
            if ( v163 != 6 )
            {
              LODWORD(v120) = ((-1640531535 * *(_DWORD *)(v156 + v108)) ^ (unsigned int)v116) >> v118;
              goto LABEL_226;
            }
            v119 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v156 + v108);
          }
          v120 = (v119 ^ v116) >> v117;
LABEL_226:
          v121 = (unsigned int)v120 >> 8 << v164;
          _X17 = v113 + 4LL * (unsigned int)v121;
          __asm { PRFM            #0, [X17] }
          if ( v96 > 4 )
          {
            __asm { PRFM            #0, [X17,#0x40] }
            _X16 = v114 + v121;
            __asm { PRFM            #0, [X16] }
            if ( v96 != 5 )
              __asm { PRFM            #0, [X16,#0x20] }
          }
          else
          {
            _X16 = v114 + v121;
            __asm { PRFM            #0, [X16] }
          }
          *(_DWORD *)(v93 + 4 * (v108++ & 7)) = v120;
        }
        while ( v112 != v108 );
      }
      *(_DWORD *)(v162 + 300) = 0;
    }
    v5 = &v65[v67];
    if ( !v159 )
    {
      v16 = &v65[v67];
      v6 = v162;
      continue;
    }
    v6 = v162;
    if ( (unsigned __int64)v5 > v166 )
      goto LABEL_265;
    v130 = v24;
    v131 = v159;
    while ( 1 )
    {
      v24 = v131;
      v131 = v130;
      if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v24] )
      {
        v23 = v24;
        v24 = v130;
        goto LABEL_265;
      }
      v132 = v5 + 4;
      v133 = &v5[-(unsigned int)v24 + 4];
      if ( v49 <= (unsigned __int64)(v5 + 4) )
      {
        v135 = (unsigned __int16 *)(v5 + 4);
      }
      else
      {
        if ( *(_QWORD *)v133 != *(_QWORD *)v132 )
        {
          v140 = __clz(__rbit64(*(_QWORD *)v132 ^ *(_QWORD *)v133)) >> 3;
          goto LABEL_254;
        }
        v134 = 0;
        v135 = (unsigned __int16 *)(v5 + 12);
        v133 = &v5[-(unsigned int)v24 + 12];
        while ( (unsigned __int64)v135 < v49 )
        {
          v137 = *(_QWORD *)v133;
          v133 += 8;
          v136 = v137;
          v139 = *(_QWORD *)v135;
          v135 += 4;
          v138 = v139;
          v134 += 8;
          if ( v136 != v139 )
          {
            v140 = v134 + (__clz(__rbit64(v138 ^ v136)) >> 3);
            goto LABEL_254;
          }
        }
      }
      if ( (unsigned __int64)v135 < v161 && *(_DWORD *)v133 == *(_DWORD *)v135 )
      {
        v133 += 4;
        v135 += 2;
      }
      if ( (unsigned __int64)v135 < v160 && *(unsigned __int16 *)v133 == *v135 )
      {
        v133 += 2;
        ++v135;
      }
      if ( (unsigned __int64)v135 < v165 && *v133 == *(_BYTE *)v135 )
        v135 = (unsigned __int16 *)((char *)v135 + 1);
      v140 = (char *)v135 - v132;
LABEL_254:
      v141 = *(_OWORD **)(v92 + 24);
      if ( (unsigned __int64)v5 <= v158 )
        *v141 = *(_OWORD *)v5;
      else
        sub_1004DD840(v141, v5, v5);
      v142 = *(_QWORD *)(v92 + 8);
      *(_WORD *)(v142 + 4) = 0;
      *(_DWORD *)v142 = 1;
      if ( v140 + 1 >= 0x10000 )
      {
        v143 = (unsigned __int64)(v142 - *(_QWORD *)v92) >> 3;
        *(_DWORD *)(v92 + 72) = 2;
        *(_DWORD *)(v92 + 76) = v143;
      }
      *(_WORD *)(v142 + 6) = v140 + 1;
      *(_QWORD *)(v92 + 8) = v142 + 8;
      v5 += v140 + 4;
      if ( !(_DWORD)v131 )
        break;
      v130 = v24;
      v23 = v131;
      v16 = v5;
      if ( (unsigned __int64)v5 > v166 )
        goto LABEL_266;
    }
    v23 = 0;
LABEL_265:
    v16 = v5;
LABEL_266:
    ;
  }
  while ( (unsigned __int64)v16 < v166 );
  a3 = v152;
  v15 = v150;
  v14 = v151;
  v22 = v149;
LABEL_268:
  if ( v14 <= v22 )
    v145 = 0;
  else
    v145 = v14;
  if ( v15 <= v22 )
    v146 = 0;
  else
    v146 = v15;
  if ( (_DWORD)v24 )
  {
    v145 = v24;
    v147 = v14 > v22;
  }
  else
  {
    v147 = 0;
  }
  if ( v147 )
    v146 = v14;
  if ( v23 )
    v146 = v23;
  *a3 = v145;
  a3[1] = v146;
  return v165 - (_QWORD)v5;
}
