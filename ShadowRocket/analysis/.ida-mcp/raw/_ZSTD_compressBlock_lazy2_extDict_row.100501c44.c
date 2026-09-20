// _ZSTD_compressBlock_lazy2_extDict_row @ 0x100501c44
__int64 __fastcall ZSTD_compressBlock_lazy2_extDict_row(__int64 a1, __int64 a2, unsigned int *a3, char *a4, __int64 a5)
{
  char *v5; // x25
  _DWORD *v7; // x28
  unsigned __int64 v8; // x6
  __int64 v9; // x21
  __int64 v10; // x9
  int v11; // w8
  unsigned int v12; // w10
  unsigned int v13; // w7
  unsigned int v14; // w10
  int v15; // w30
  __int64 v16; // x24
  unsigned int v17; // w26
  char *v18; // x27
  __int64 v19; // x10
  int v20; // w12
  int v21; // w12
  int v22; // w11
  __int64 v23; // x11
  __int64 v24; // x12
  __int64 v25; // x13
  int v26; // w1
  __int64 v27; // x17
  char v28; // w0
  char v29; // w1
  unsigned __int64 v30; // x3
  unsigned __int64 v31; // x3
  __int64 v32; // x4
  int v44; // w23
  int v45; // w10
  int v46; // w11
  __int64 v48; // x8
  __int64 v49; // x9
  bool v50; // cc
  unsigned int v51; // w12
  _DWORD *v52; // x9
  char *v53; // x3
  __int64 v54; // x0
  unsigned __int64 v55; // x20
  unsigned __int64 v56; // x0
  unsigned __int64 v57; // x21
  unsigned __int64 v58; // x8
  unsigned __int64 v59; // x20
  __int64 v60; // x22
  char *v61; // x26
  unsigned __int64 v62; // x19
  unsigned __int64 v63; // x28
  unsigned int v64; // w13
  int v65; // w20
  _DWORD *v66; // x19
  int v67; // w10
  __int64 v69; // x8
  __int64 v70; // x9
  _DWORD *v72; // x9
  char *v73; // x3
  unsigned __int64 v74; // x0
  char *v75; // x1
  unsigned __int64 v76; // x0
  unsigned __int64 v77; // x20
  unsigned int v78; // w13
  _DWORD *v79; // x19
  int v80; // w10
  __int64 v82; // x8
  __int64 v83; // x9
  _DWORD *v85; // x9
  char *v86; // x3
  unsigned __int64 v87; // x0
  char *v88; // x1
  unsigned __int64 v89; // x0
  unsigned int v90; // w10
  __int64 v91; // x9
  unsigned __int64 v92; // x8
  __int64 v93; // x11
  unsigned __int8 *v94; // x10
  unsigned __int8 *v95; // x9
  unsigned __int8 *v96; // x11
  __int64 v97; // x20
  _OWORD *v98; // x0
  unsigned int v99; // w0
  __int64 v100; // x8
  _DWORD *v101; // x5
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
  __int64 v130; // x0
  __int64 v131; // x19
  int v132; // w10
  int v133; // w11
  __int64 v135; // x8
  __int64 v136; // x9
  _DWORD *v138; // x9
  char *v139; // x3
  __int64 v140; // x26
  _OWORD *v141; // x0
  __int64 v142; // x8
  unsigned __int64 v143; // x10
  unsigned __int64 v144; // x10
  unsigned __int64 v147; // [xsp+10h] [xbp-F0h]
  _DWORD *v148; // [xsp+18h] [xbp-E8h]
  unsigned int v149; // [xsp+24h] [xbp-DCh]
  __int64 v150; // [xsp+28h] [xbp-D8h]
  unsigned int v151; // [xsp+34h] [xbp-CCh]
  unsigned __int64 v152; // [xsp+38h] [xbp-C8h]
  char *v153; // [xsp+40h] [xbp-C0h]
  __int64 v154; // [xsp+50h] [xbp-B0h]
  unsigned __int64 v155; // [xsp+58h] [xbp-A8h]
  unsigned __int64 v156; // [xsp+60h] [xbp-A0h]
  _DWORD *v157; // [xsp+68h] [xbp-98h]
  unsigned int v158; // [xsp+74h] [xbp-8Ch]
  __int64 v159; // [xsp+78h] [xbp-88h]
  unsigned int v160; // [xsp+84h] [xbp-7Ch]
  char *v161; // [xsp+88h] [xbp-78h]
  int v162; // [xsp+94h] [xbp-6Ch]
  __int64 v163; // [xsp+98h] [xbp-68h]
  unsigned int v164[4]; // [xsp+A0h] [xbp-60h] BYREF

  v5 = a4;
  v7 = (_DWORD *)a1;
  v161 = &a4[a5];
  v8 = (unsigned __int64)&a4[a5 - 16];
  v9 = *(_QWORD *)(a1 + 8);
  v159 = *(_QWORD *)(a1 + 16);
  v10 = *(unsigned int *)(a1 + 28);
  v163 = *(unsigned int *)(a1 + 24);
  v11 = *(_DWORD *)(a1 + 256);
  v12 = *(_DWORD *)(a1 + 272);
  if ( v12 >= 6 )
    v12 = 6;
  if ( v12 <= 4 )
    v12 = 4;
  v160 = v12;
  v13 = *(_DWORD *)(a1 + 268);
  if ( v13 >= 6 )
    v14 = 6;
  else
    v14 = *(_DWORD *)(a1 + 268);
  if ( v14 <= 4 )
    v15 = 4;
  else
    v15 = v14;
  v16 = *a3;
  v17 = a3[1];
  *(_DWORD *)(a1 + 300) = 0;
  v155 = v9 + v163;
  if ( (char *)(v9 + v163) == a4 )
    v18 = a4 + 1;
  else
    v18 = a4;
  v19 = *(unsigned int *)(a1 + 44);
  v20 = v8 - (v9 + v19);
  if ( (unsigned int)(v20 + 1) < 8 )
    v21 = v20 + 1;
  else
    v21 = 8;
  if ( v8 >= v9 + v19 )
    v22 = v21;
  else
    v22 = 0;
  v23 = (unsigned int)(v22 + v19);
  if ( (unsigned int)v19 < (unsigned int)v23 )
  {
    v24 = *(_QWORD *)(a1 + 112);
    v25 = *(_QWORD *)(a1 + 56);
    v26 = *(_DWORD *)(a1 + 52);
    v27 = *(_QWORD *)(a1 + 96);
    v28 = 56 - v26;
    v29 = 24 - v26;
    do
    {
      if ( v160 == 5 )
      {
        v30 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v9 + v19);
      }
      else
      {
        if ( v160 != 6 )
        {
          LODWORD(v31) = ((-1640531535 * *(_DWORD *)(v9 + v19)) ^ (unsigned int)v27) >> v29;
          goto LABEL_28;
        }
        v30 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v9 + v19);
      }
      v31 = (v30 ^ v27) >> v28;
LABEL_28:
      v32 = (unsigned int)v31 >> 8 << v15;
      _X5 = v24 + 4LL * (unsigned int)v32;
      __asm { PRFM            #0, [X5] }
      if ( v13 > 4 )
      {
        __asm { PRFM            #0, [X5,#0x40] }
        _X4 = v25 + v32;
        __asm { PRFM            #0, [X4] }
        if ( v13 != 5 )
          __asm { PRFM            #0, [X4,#0x20] }
      }
      else
      {
        _X4 = v25 + v32;
        __asm { PRFM            #0, [X4] }
      }
      v7[(v19++ & 7) + 16] = v31;
    }
    while ( v23 != v19 );
  }
  if ( (unsigned __int64)v18 < v8 )
  {
    v149 = v13;
    v147 = v159 + v10;
    v158 = 1 << v11;
    v152 = (unsigned __int64)(v161 - 32);
    v148 = v7 + 16;
    v156 = v8;
    v154 = v9;
    v162 = v15;
    v150 = a2;
    v157 = v7;
    while ( 1 )
    {
      v44 = (_DWORD)v18 - v9;
      v45 = (_DWORD)v18 - v9 + 1;
      v46 = v45 - v158;
      if ( v45 - v7[7] <= v158 || v7[10] != 0 )
        v46 = v7[7];
      v48 = (unsigned int)(v45 - v16);
      v49 = v159;
      if ( (unsigned int)v48 >= (unsigned int)v163 )
        v49 = v9;
      v50 = (unsigned int)v16 > v45 - v46 || (unsigned int)(v48 - v163) > 0xFFFFFFFC;
      v51 = v160;
      if ( v50 || (v52 = (_DWORD *)(v49 + v48), *(_DWORD *)(v18 + 1) != *v52) )
      {
        v55 = 0;
      }
      else
      {
        v53 = (unsigned int)v48 >= (unsigned int)v163 ? v161 : (char *)(v159 + v163);
        v54 = sub_1004ECFC8(v18 + 5, v52 + 1, v161, v53, v155);
        v15 = v162;
        v55 = v54 + 4;
        v51 = v160;
      }
      *(_QWORD *)v164 = 999999999;
      if ( v51 == 6 )
      {
        if ( v15 == 6 )
          v56 = sub_10050A0D4(v7, v18, v161, v164);
        else
          v56 = v15 == 5 ? sub_100509B00(v7, v18, v161, v164) : sub_100509544(v7, v18, v161, v164);
      }
      else if ( v51 == 5 )
      {
        if ( v15 == 6 )
          v56 = sub_100508F5C(v7, v18, v161, v164);
        else
          v56 = v15 == 5 ? sub_100508988(v7, v18, v161, v164) : sub_1005083CC(v7, v18, v161, v164);
      }
      else if ( v15 == 6 )
      {
        v56 = sub_100507DE8(v7, v18, v161, v164);
      }
      else
      {
        v56 = v15 == 5 ? sub_100507818(v7, v18, v161, v164) : sub_100507260(v7, v18, v161, v164);
      }
      v57 = v56 <= v55 ? v55 : v56;
      if ( v57 >= 4 )
        break;
      v58 = v18 - v5;
      v18 += ((unsigned __int64)(v18 - v5) >> 8) + 1;
      v7[75] = v58 > 0x8FF;
      v59 = v156;
      v9 = v154;
      v15 = v162;
LABEL_244:
      if ( (unsigned __int64)v18 >= v59 )
        goto LABEL_245;
    }
    v151 = v17;
    if ( v56 <= v55 )
      v60 = 1;
    else
      v60 = *(_QWORD *)v164;
    if ( v56 <= v55 )
      v61 = v18 + 1;
    else
      v61 = v18;
    v153 = v61;
    v62 = v60;
    v63 = v57;
    v64 = v160;
    v15 = v162;
    if ( (unsigned __int64)v18 < v156 )
    {
      do
      {
        v61 = v18 + 1;
        v65 = v44 + 1;
        if ( v60 )
        {
          v66 = v157;
          v67 = v65 - v158;
          if ( v65 - v157[7] <= v158 || v157[10] != 0 )
            v67 = v157[7];
          v69 = (unsigned int)(v65 - v16);
          v70 = v154;
          if ( (unsigned int)v69 < (unsigned int)v163 )
            v70 = v159;
          if ( (unsigned int)v16 <= v65 - v67 && (unsigned int)(v69 - v163) <= 0xFFFFFFFC )
          {
            v72 = (_DWORD *)(v70 + v69);
            if ( *(_DWORD *)v61 == *v72 )
            {
              if ( (unsigned int)v69 >= (unsigned int)v163 )
                v73 = v161;
              else
                v73 = (char *)(v159 + v163);
              v74 = sub_1004ECFC8(v18 + 5, v72 + 1, v161, v73, v155);
              if ( v74 > 0xFFFFFFFFFFFFFFFBLL )
              {
                v64 = v160;
              }
              else
              {
                v64 = v160;
                if ( 3 * ((int)v74 + 4) > (int)(__clz(v60) + 3 * v57 - 30) )
                {
                  v153 = v18 + 1;
                  v60 = 1;
                  v57 = v74 + 4;
                }
              }
            }
          }
        }
        else
        {
          v66 = v157;
        }
        *(_QWORD *)v164 = 999999999;
        v75 = v18 + 1;
        if ( v64 == 6 )
        {
          if ( v162 == 6 )
          {
            v76 = sub_10050A0D4(v66, v75, v161, v164);
          }
          else if ( v162 == 5 )
          {
            v76 = sub_100509B00(v66, v75, v161, v164);
          }
          else
          {
            v76 = sub_100509544(v66, v75, v161, v164);
          }
        }
        else if ( v64 == 5 )
        {
          if ( v162 == 6 )
          {
            v76 = sub_100508F5C(v66, v75, v161, v164);
          }
          else if ( v162 == 5 )
          {
            v76 = sub_100508988(v66, v75, v161, v164);
          }
          else
          {
            v76 = sub_1005083CC(v66, v75, v161, v164);
          }
        }
        else if ( v162 == 6 )
        {
          v76 = sub_100507DE8(v66, v75, v161, v164);
        }
        else if ( v162 == 5 )
        {
          v76 = sub_100507818(v66, v75, v161, v164);
        }
        else
        {
          v76 = sub_100507260(v66, v75, v161, v164);
        }
        v63 = v76;
        v15 = v162;
        if ( v76 < 4
          || (v62 = *(_QWORD *)v164, (int)(__clz(v164[0]) + 4 * v76 - 31) <= (int)(__clz(v60) + 4 * v57 - 27)) )
        {
          v77 = v156;
          v78 = v160;
          if ( (unsigned __int64)v61 >= v156 )
          {
            v61 = v153;
            v62 = v60;
            v63 = v57;
            break;
          }
          v61 = v18 + 2;
          v44 += 2;
          if ( v60 )
          {
            v79 = v157;
            v80 = v44 - v158;
            if ( v44 - v157[7] <= v158 || v157[10] != 0 )
              v80 = v157[7];
            v82 = (unsigned int)(v44 - v16);
            v83 = v154;
            if ( (unsigned int)v82 < (unsigned int)v163 )
              v83 = v159;
            if ( (unsigned int)v16 <= v44 - v80 && (unsigned int)(v82 - v163) <= 0xFFFFFFFC )
            {
              v85 = (_DWORD *)(v83 + v82);
              if ( *(_DWORD *)v61 == *v85 )
              {
                if ( (unsigned int)v82 >= (unsigned int)v163 )
                  v86 = v161;
                else
                  v86 = (char *)(v159 + v163);
                v87 = sub_1004ECFC8(v18 + 6, v85 + 1, v161, v86, v155);
                if ( v87 > 0xFFFFFFFFFFFFFFFBLL )
                {
                  v78 = v160;
                }
                else
                {
                  v78 = v160;
                  if ( (int)(__clz(v60) + 4 * v57 - 30) < 4 * ((int)v87 + 4) )
                  {
                    v153 = v18 + 2;
                    v60 = 1;
                    v57 = v87 + 4;
                  }
                }
              }
            }
          }
          else
          {
            v79 = v157;
          }
          *(_QWORD *)v164 = 999999999;
          v88 = v18 + 2;
          if ( v78 == 6 )
          {
            if ( v162 == 6 )
            {
              v89 = sub_10050A0D4(v79, v88, v161, v164);
            }
            else if ( v162 == 5 )
            {
              v89 = sub_100509B00(v79, v88, v161, v164);
            }
            else
            {
              v89 = sub_100509544(v79, v88, v161, v164);
            }
          }
          else if ( v78 == 5 )
          {
            if ( v162 == 6 )
            {
              v89 = sub_100508F5C(v79, v88, v161, v164);
            }
            else if ( v162 == 5 )
            {
              v89 = sub_100508988(v79, v88, v161, v164);
            }
            else
            {
              v89 = sub_1005083CC(v79, v88, v161, v164);
            }
          }
          else if ( v162 == 6 )
          {
            v89 = sub_100507DE8(v79, v88, v161, v164);
          }
          else if ( v162 == 5 )
          {
            v89 = sub_100507818(v79, v88, v161, v164);
          }
          else
          {
            v89 = sub_100507260(v79, v88, v161, v164);
          }
          v63 = v89;
          if ( v89 < 4
            || (v62 = *(_QWORD *)v164, (int)(__clz(v164[0]) + 4 * v89 - 31) <= (int)(__clz(v60) + 4 * v57 - 24)) )
          {
            v61 = v153;
            v62 = v60;
            v63 = v57;
            v15 = v162;
            break;
          }
          v64 = v160;
          v15 = v162;
        }
        else
        {
          ++v44;
          v77 = v156;
          v64 = v160;
        }
        v18 = v61;
        v57 = v63;
        v60 = v62;
        v153 = v61;
      }
      while ( (unsigned __int64)v61 < v77 );
    }
    if ( v62 <= 3 )
    {
      v9 = v154;
    }
    else
    {
      v9 = v154;
      v90 = (_DWORD)v61 - (v62 + v154) + 3;
      if ( (unsigned int)v163 <= v90 )
        v91 = v154;
      else
        v91 = v159;
      v92 = v155;
      if ( (unsigned int)v163 > v90 )
        v92 = v147;
      if ( v61 > v5 && v91 + (unsigned __int64)v90 > v92 )
      {
        v93 = v90;
        v94 = (unsigned __int8 *)(v61 - 1);
        v95 = (unsigned __int8 *)(v91 + v93 - 1);
        while ( *v94 == *v95 )
        {
          ++v63;
          v96 = v94 - 1;
          if ( v94 > (unsigned __int8 *)v5 )
          {
            --v94;
            v50 = (unsigned __int64)v95-- > v92;
            if ( v50 )
              continue;
          }
          v61 = (char *)(v96 + 1);
          goto LABEL_184;
        }
        v61 = (char *)(v94 + 1);
      }
LABEL_184:
      v151 = v16;
      v16 = (unsigned int)(v62 - 3);
    }
    v97 = v61 - v5;
    v98 = *(_OWORD **)(v150 + 24);
    if ( (unsigned __int64)v61 <= v152 )
    {
      *v98 = *(_OWORD *)v5;
      v103 = *(_QWORD *)(v150 + 24);
      if ( (unsigned __int64)v97 <= 0x10 )
      {
        *(_QWORD *)(v150 + 24) = v103 + v97;
        v100 = *(_QWORD *)(v150 + 8);
        v99 = v160;
        v101 = v148;
        goto LABEL_195;
      }
      *(_OWORD *)(v103 + 16) = *((_OWORD *)v5 + 1);
      v99 = v160;
      if ( v97 >= 33 )
      {
        v104 = v103 + v97;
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
    }
    else
    {
      sub_1004DD840(v98, v5, v61);
      v15 = v162;
      v99 = v160;
    }
    *(_QWORD *)(v150 + 24) += v97;
    v100 = *(_QWORD *)(v150 + 8);
    v101 = v148;
    if ( (unsigned __int64)v97 >= 0x10000 )
    {
      v102 = (unsigned __int64)(v100 - *(_QWORD *)v150) >> 3;
      *(_DWORD *)(v150 + 72) = 1;
      *(_DWORD *)(v150 + 76) = v102;
    }
LABEL_195:
    *(_WORD *)(v100 + 4) = v97;
    *(_DWORD *)v100 = v62;
    if ( v63 - 3 >= 0x10000 )
    {
      v144 = (unsigned __int64)(v100 - *(_QWORD *)v150) >> 3;
      *(_DWORD *)(v150 + 72) = 2;
      *(_DWORD *)(v150 + 76) = v144;
    }
    *(_WORD *)(v100 + 6) = v63 - 3;
    *(_QWORD *)(v150 + 8) = v100 + 8;
    v59 = v156;
    if ( v157[75] )
    {
      v108 = (unsigned int)v157[11];
      v109 = v156 - (v9 + v108);
      if ( (unsigned int)(v109 + 1) < 8 )
        v110 = v109 + 1;
      else
        v110 = 8;
      if ( v156 >= v9 + v108 )
        v111 = v110;
      else
        v111 = 0;
      v112 = (unsigned int)(v111 + v108);
      if ( (unsigned int)v108 < (unsigned int)v112 )
      {
        v113 = *((_QWORD *)v157 + 14);
        v114 = *((_QWORD *)v157 + 7);
        v115 = v157[13];
        v116 = *((_QWORD *)v157 + 12);
        v117 = 56 - v115;
        v118 = 24 - v115;
        do
        {
          if ( v99 == 5 )
          {
            v119 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v9 + v108);
          }
          else
          {
            if ( v99 != 6 )
            {
              LODWORD(v120) = ((-1640531535 * *(_DWORD *)(v9 + v108)) ^ (unsigned int)v116) >> v118;
              goto LABEL_212;
            }
            v119 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v9 + v108);
          }
          v120 = (v119 ^ v116) >> v117;
LABEL_212:
          v121 = (unsigned int)v120 >> 8 << v162;
          _X17 = v113 + 4LL * (unsigned int)v121;
          __asm { PRFM            #0, [X17] }
          if ( v149 > 4 )
          {
            __asm { PRFM            #0, [X17,#0x40] }
            _X16 = v114 + v121;
            __asm { PRFM            #0, [X16] }
            if ( v149 != 5 )
              __asm { PRFM            #0, [X16,#0x20] }
          }
          else
          {
            _X16 = v114 + v121;
            __asm { PRFM            #0, [X16] }
          }
          v101[v108++ & 7] = v120;
        }
        while ( v112 != v108 );
      }
      v157[75] = 0;
    }
    v5 = &v61[v63];
    if ( (unsigned __int64)&v61[v63] <= v156 )
    {
      v130 = v16;
      v131 = v151;
      v7 = v157;
      while ( 1 )
      {
        v16 = v131;
        v131 = v130;
        v132 = (_DWORD)v5 - v9;
        v133 = (_DWORD)v5 - v9 - v158;
        if ( (int)v5 - (int)v9 - v157[7] <= v158 || v157[10] != 0 )
          v133 = v157[7];
        v135 = (unsigned int)(v132 - v16);
        v136 = v159;
        if ( (unsigned int)v135 >= (unsigned int)v163 )
          v136 = v9;
        if ( (unsigned int)v16 > v132 - v133 || (unsigned int)(v135 - v163) > 0xFFFFFFFC )
          break;
        v138 = (_DWORD *)(v136 + v135);
        if ( *(_DWORD *)v5 != *v138 )
          break;
        if ( (unsigned int)v135 >= (unsigned int)v163 )
          v139 = v161;
        else
          v139 = (char *)(v159 + v163);
        v140 = sub_1004ECFC8(v5 + 4, v138 + 1, v161, v139, v155);
        v141 = *(_OWORD **)(v150 + 24);
        if ( (unsigned __int64)v5 <= v152 )
          *v141 = *(_OWORD *)v5;
        else
          sub_1004DD840(v141, v5, v5);
        v142 = *(_QWORD *)(v150 + 8);
        *(_WORD *)(v142 + 4) = 0;
        *(_DWORD *)v142 = 1;
        v15 = v162;
        if ( (unsigned __int64)(v140 + 1) >= 0x10000 )
        {
          v143 = (unsigned __int64)(v142 - *(_QWORD *)v150) >> 3;
          *(_DWORD *)(v150 + 72) = 2;
          *(_DWORD *)(v150 + 76) = v143;
        }
        *(_WORD *)(v142 + 6) = v140 + 1;
        v5 += v140 + 4;
        *(_QWORD *)(v150 + 8) = v142 + 8;
        v130 = v16;
        v17 = v131;
        v18 = v5;
        if ( (unsigned __int64)v5 > v156 )
          goto LABEL_244;
      }
      v17 = v16;
      v16 = v130;
      v18 = v5;
    }
    else
    {
      v18 = &v61[v63];
      v7 = v157;
      v17 = v151;
    }
    goto LABEL_244;
  }
LABEL_245:
  *a3 = v16;
  a3[1] = v17;
  return v161 - v5;
}
