// _ZSTD_compressBlock_lazy_row @ 0x1004f86e4
unsigned __int64 __fastcall ZSTD_compressBlock_lazy_row(__int64 a1, __int64 a2, unsigned int *a3, char *a4, __int64 a5)
{
  char *v5; // x23
  __int64 v6; // x28
  unsigned __int64 v7; // x22
  unsigned __int64 v8; // x25
  __int64 v9; // x4
  __int64 v10; // x9
  unsigned __int64 v11; // x19
  unsigned int v12; // w8
  int v13; // w30
  unsigned int v14; // w8
  unsigned int v15; // w3
  unsigned int v16; // w7
  char *v17; // x26
  unsigned int v18; // w8
  int v19; // w12
  __int64 v20; // x8
  unsigned int v22; // w9
  unsigned int v23; // w0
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
  unsigned int v35; // w27
  unsigned __int64 v36; // x16
  unsigned __int64 v37; // x16
  __int64 v38; // x17
  unsigned __int64 v50; // x27
  unsigned __int64 v51; // x19
  char *v52; // x8
  char *v53; // x10
  __int64 v54; // x11
  unsigned __int16 *v55; // x9
  __int64 v56; // x12
  __int64 v57; // t1
  __int64 v58; // x13
  __int64 v59; // t1
  unsigned __int64 v60; // x8
  unsigned __int64 v61; // x0
  unsigned __int64 v62; // x20
  unsigned __int64 v63; // x8
  bool v64; // cc
  __int64 v65; // x19
  char *v66; // x22
  unsigned __int16 *v67; // x21
  __int64 v68; // x14
  char *v69; // x25
  __int64 v70; // x0
  unsigned __int64 v71; // x2
  char *v72; // x8
  char *v73; // x10
  __int64 v74; // x10
  unsigned __int16 *v75; // x9
  unsigned int v76; // w13
  __int64 v77; // x10
  __int64 v78; // x11
  __int64 v79; // t1
  char *v80; // x1
  unsigned __int64 v81; // x0
  unsigned __int64 v82; // x27
  unsigned __int64 v83; // x28
  unsigned __int64 v84; // x8
  unsigned __int64 v85; // x8
  __int64 v86; // x21
  unsigned int v87; // w20
  unsigned __int64 v88; // x3
  __int64 v89; // x26
  unsigned __int64 v90; // x9
  char *v91; // x8
  char v92; // w22
  int v93; // t1
  char *v94; // x10
  __int64 v95; // x19
  _OWORD *v96; // x0
  __int64 v97; // x8
  unsigned __int64 v98; // x9
  __int64 v99; // x9
  unsigned __int64 v100; // x8
  _OWORD *v101; // x9
  __int128 *v102; // x10
  __int128 v103; // t1
  __int64 v104; // x8
  int v105; // w10
  int v106; // w10
  int v107; // w9
  __int64 v108; // x9
  __int64 v109; // x10
  __int64 v110; // x11
  int v111; // w14
  __int64 v112; // x12
  char v113; // w13
  char v114; // w14
  unsigned __int64 v115; // x15
  unsigned __int64 v116; // x15
  __int64 v117; // x16
  __int64 v126; // x8
  __int64 v127; // x19
  char *v128; // x8
  char *v129; // x10
  unsigned __int64 v130; // x3
  __int64 v131; // x11
  unsigned __int16 *v132; // x9
  __int64 v133; // x12
  __int64 v134; // t1
  __int64 v135; // x13
  __int64 v136; // t1
  unsigned __int64 v137; // x20
  _OWORD *v138; // x0
  __int64 v139; // x8
  unsigned __int64 v140; // x10
  unsigned __int64 v141; // x10
  unsigned int v142; // w8
  unsigned int v143; // w9
  bool v144; // cc
  unsigned int v146; // [xsp+0h] [xbp-E0h]
  unsigned int v147; // [xsp+4h] [xbp-DCh]
  unsigned int *v148; // [xsp+8h] [xbp-D8h]
  unsigned int v149; // [xsp+14h] [xbp-CCh]
  unsigned __int64 v150; // [xsp+18h] [xbp-C8h]
  __int64 v151; // [xsp+20h] [xbp-C0h]
  __int64 v152; // [xsp+28h] [xbp-B8h]
  unsigned int v154; // [xsp+38h] [xbp-A8h]
  unsigned int v155; // [xsp+3Ch] [xbp-A4h]
  unsigned __int64 v156; // [xsp+40h] [xbp-A0h]
  __int64 v157; // [xsp+48h] [xbp-98h]
  unsigned __int64 v158; // [xsp+50h] [xbp-90h]
  unsigned __int64 v159; // [xsp+58h] [xbp-88h]
  unsigned __int64 v160; // [xsp+60h] [xbp-80h]
  unsigned __int64 v161; // [xsp+68h] [xbp-78h]
  unsigned __int64 v162; // [xsp+78h] [xbp-68h]
  unsigned int v163; // [xsp+80h] [xbp-60h]
  int v164; // [xsp+84h] [xbp-5Ch]
  __int64 v165; // [xsp+88h] [xbp-58h] BYREF

  v5 = a4;
  v6 = a1;
  v7 = (unsigned __int64)&a4[a5];
  v8 = (unsigned __int64)&a4[a5 - 16];
  v9 = *(_QWORD *)(a1 + 8);
  v10 = *(unsigned int *)(a1 + 24);
  v11 = v9 + v10;
  v12 = *(_DWORD *)(a1 + 272);
  if ( v12 >= 6 )
    v12 = 6;
  if ( v12 <= 4 )
    v13 = 4;
  else
    v13 = v12;
  v14 = *(_DWORD *)(a1 + 268);
  v154 = v14;
  if ( v14 >= 6 )
    v14 = 6;
  if ( v14 <= 4 )
    v14 = 4;
  v163 = v14;
  v15 = *a3;
  v16 = a3[1];
  if ( (_DWORD)v5 == (_DWORD)v11 )
    v17 = v5 + 1;
  else
    v17 = v5;
  v18 = 1 << *(_DWORD *)(a1 + 256);
  v19 = (_DWORD)v17 - v9 - v18;
  v64 = (int)v17 - (int)v9 - (int)v10 > v18;
  v20 = *(unsigned int *)(a1 + 44);
  if ( v64 && *(_DWORD *)(a1 + 40) == 0 )
    LODWORD(v10) = v19;
  v22 = (_DWORD)v17 - v9 - v10;
  if ( v16 <= v22 )
    v23 = a3[1];
  else
    v23 = 0;
  v149 = v22;
  if ( v15 <= v22 )
    v24 = v15;
  else
    v24 = 0;
  *(_DWORD *)(v6 + 300) = 0;
  v25 = v8 - (v9 + v20);
  if ( (unsigned int)(v25 + 1) < 8 )
    v26 = v25 + 1;
  else
    v26 = 8;
  if ( v8 >= v9 + v20 )
    v27 = v26;
  else
    v27 = 0;
  v28 = (unsigned int)(v27 + v20);
  if ( (unsigned int)v20 < (unsigned int)v28 )
  {
    v29 = *(_QWORD *)(v6 + 112);
    v30 = *(_QWORD *)(v6 + 56);
    v31 = *(_DWORD *)(v6 + 52);
    v32 = *(_QWORD *)(v6 + 96);
    v33 = 56 - v31;
    v34 = 24 - v31;
    v35 = v23;
    do
    {
      if ( v13 == 5 )
      {
        v36 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v9 + v20);
      }
      else
      {
        if ( v13 != 6 )
        {
          LODWORD(v37) = ((-1640531535 * *(_DWORD *)(v9 + v20)) ^ (unsigned int)v32) >> v34;
          goto LABEL_38;
        }
        v36 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v9 + v20);
      }
      v37 = (v36 ^ v32) >> v33;
LABEL_38:
      v38 = (unsigned int)v37 >> 8 << v163;
      _X0 = v29 + 4LL * (unsigned int)v38;
      __asm { PRFM            #0, [X0] }
      if ( v154 > 4 )
      {
        __asm { PRFM            #0, [X0,#0x40] }
        _X17 = v30 + v38;
        __asm { PRFM            #0, [X17] }
        v23 = v35;
        if ( v154 != 5 )
          __asm { PRFM            #0, [X17,#0x20] }
      }
      else
      {
        _X17 = v30 + v38;
        __asm { PRFM            #0, [X17] }
        v23 = v35;
      }
      *(_DWORD *)(v6 + 64 + 4 * (v20++ & 7)) = v37;
    }
    while ( v28 != v20 );
  }
  if ( (unsigned __int64)v17 >= v8 )
    goto LABEL_225;
  v150 = v11;
  v146 = v16;
  v147 = v15;
  v152 = v9;
  v148 = a3;
  v50 = v7 - 7;
  v159 = v7 - 1;
  v160 = v7 - 3;
  v162 = v7 - 32;
  v151 = v6 + 64;
  v164 = v13;
  v157 = v6;
  v158 = v7;
  v161 = v8;
  v156 = v7 - 7;
  do
  {
    v51 = 0;
    if ( (_DWORD)v24 && *(_DWORD *)&v17[-(unsigned int)v24 + 1] == *(_DWORD *)(v17 + 1) )
    {
      v52 = v17 + 5;
      v53 = &v17[-(unsigned int)v24 + 5];
      if ( v50 <= (unsigned __int64)(v17 + 5) )
      {
        v55 = (unsigned __int16 *)(v17 + 5);
      }
      else
      {
        if ( *(_QWORD *)v53 != *(_QWORD *)v52 )
        {
          v60 = __clz(__rbit64(*(_QWORD *)v52 ^ *(_QWORD *)v53)) >> 3;
LABEL_65:
          v51 = v60 + 4;
          goto LABEL_66;
        }
        v54 = 0;
        v55 = (unsigned __int16 *)(v17 + 13);
        v53 = &v17[-(unsigned int)v24 + 13];
        while ( (unsigned __int64)v55 < v50 )
        {
          v57 = *(_QWORD *)v53;
          v53 += 8;
          v56 = v57;
          v59 = *(_QWORD *)v55;
          v55 += 4;
          v58 = v59;
          v54 += 8;
          if ( v56 != v59 )
          {
            v60 = v54 + (__clz(__rbit64(v58 ^ v56)) >> 3);
            goto LABEL_65;
          }
        }
      }
      if ( (unsigned __int64)v55 < v160 && *(_DWORD *)v53 == *(_DWORD *)v55 )
      {
        v53 += 4;
        v55 += 2;
      }
      if ( (unsigned __int64)v55 < v159 && *(unsigned __int16 *)v53 == *v55 )
      {
        v53 += 2;
        ++v55;
      }
      if ( (unsigned __int64)v55 < v7 && *v53 == *(_BYTE *)v55 )
        v55 = (unsigned __int16 *)((char *)v55 + 1);
      v60 = (char *)v55 - v52;
      goto LABEL_65;
    }
LABEL_66:
    v165 = 999999999;
    v155 = v23;
    if ( v13 == 6 )
    {
      if ( v163 == 6 )
      {
        v61 = sub_1005062BC(v6, v17, v7, &v165);
      }
      else if ( v163 == 5 )
      {
        v61 = sub_100505D6C(v6, v17, v7, &v165);
      }
      else
      {
        v61 = sub_100505834(v6, v17, v7, &v165);
      }
    }
    else if ( v13 == 5 )
    {
      if ( v163 == 6 )
      {
        v61 = sub_1005052D8(v6, v17, v7, &v165);
      }
      else if ( v163 == 5 )
      {
        v61 = sub_100504D88(v6, v17, v7, &v165);
      }
      else
      {
        v61 = sub_100504850(v6, v17, v7, &v165);
      }
    }
    else if ( v163 == 6 )
    {
      v61 = sub_1005042F8(v6, v17, v7, &v165);
    }
    else if ( v163 == 5 )
    {
      v61 = sub_100503DAC(v6, v17, v7, &v165);
    }
    else
    {
      v61 = sub_100503878(v6, v17, v7, &v165);
    }
    if ( v61 <= v51 )
      v62 = v51;
    else
      v62 = v61;
    if ( v62 < 4 )
    {
      v63 = v17 - v5;
      v17 += ((unsigned __int64)(v17 - v5) >> 8) + 1;
      *(_DWORD *)(v6 + 300) = v63 > 0x7FF;
      v13 = v164;
      v23 = v155;
      continue;
    }
    v64 = v61 > v51;
    if ( v61 <= v51 )
      v65 = 1;
    else
      v65 = v165;
    if ( v64 )
      v66 = v17;
    else
      v66 = v17 + 1;
    v13 = v164;
    if ( (unsigned __int64)v17 >= v8 )
    {
      v69 = v66;
      v83 = v65;
      v82 = v62;
      goto LABEL_144;
    }
    v67 = (unsigned __int16 *)(v17 + 13);
    v68 = -(__int64)(unsigned int)v24;
    while ( 1 )
    {
      v69 = v17 + 1;
      if ( !v65 )
      {
        v70 = v157;
        v71 = v158;
LABEL_105:
        v76 = v163;
        goto LABEL_106;
      }
      v70 = v157;
      v71 = v158;
      if ( !(_DWORD)v24 || *(_DWORD *)v69 != *(_DWORD *)&v69[v68] )
        goto LABEL_105;
      v72 = v17 + 5;
      v73 = &v17[v68 + 5];
      if ( v156 <= (unsigned __int64)(v17 + 5) )
      {
        v75 = (unsigned __int16 *)(v17 + 5);
        v76 = v163;
      }
      else
      {
        v74 = *(_QWORD *)v73;
        v75 = v67;
        v76 = v163;
        if ( v74 != *(_QWORD *)v72 )
        {
          v84 = __clz(__rbit64(*(_QWORD *)v72 ^ v74)) >> 3;
LABEL_140:
          v85 = v84 + 4;
          if ( 3 * (int)v85 > (int)(3 * v62 + __clz(v65) - 30) )
          {
            v66 = v17 + 1;
            v65 = 1;
            v62 = v85;
          }
          goto LABEL_106;
        }
        while ( (unsigned __int64)v75 < v156 )
        {
          v77 = *(_QWORD *)((char *)v75 + v68);
          v79 = *(_QWORD *)v75;
          v75 += 4;
          v78 = v79;
          if ( v77 != v79 )
          {
            v75 = (unsigned __int16 *)((char *)v75 + (__clz(__rbit64(v78 ^ v77)) >> 3) - 8);
            goto LABEL_139;
          }
        }
        v73 = (char *)v75 + v68;
      }
      if ( (unsigned __int64)v75 < v160 && *(_DWORD *)v73 == *(_DWORD *)v75 )
      {
        v75 += 2;
        v73 += 4;
      }
      if ( (unsigned __int64)v75 < v159 && *(unsigned __int16 *)v73 == *v75 )
      {
        ++v75;
        v73 += 2;
      }
      if ( (unsigned __int64)v75 < v158 && *v73 == *(_BYTE *)v75 )
        v75 = (unsigned __int16 *)((char *)v75 + 1);
LABEL_139:
      v84 = (char *)v75 - v72;
      if ( v84 <= 0xFFFFFFFFFFFFFFFBLL )
        goto LABEL_140;
LABEL_106:
      v165 = 999999999;
      v80 = v17 + 1;
      if ( v164 == 6 )
      {
        if ( v76 == 6 )
          v81 = sub_1005062BC(v70, v80, v71, &v165);
        else
          v81 = v76 == 5 ? sub_100505D6C(v70, v80, v71, &v165) : sub_100505834(v70, v80, v71, &v165);
      }
      else if ( v164 == 5 )
      {
        if ( v76 == 6 )
          v81 = sub_1005052D8(v70, v80, v71, &v165);
        else
          v81 = v76 == 5 ? sub_100504D88(v70, v80, v71, &v165) : sub_100504850(v70, v80, v71, &v165);
      }
      else if ( v76 == 6 )
      {
        v81 = sub_1005042F8(v70, v80, v71, &v165);
      }
      else
      {
        v81 = v76 == 5 ? sub_100503DAC(v70, v80, v71, &v165) : sub_100503878(v70, v80, v71, &v165);
      }
      v82 = v81;
      v68 = -(__int64)(unsigned int)v24;
      if ( v81 < 4 )
        break;
      v83 = v165;
      if ( (int)(__clz(v165) + 4 * v81 - 31) <= (int)(__clz(v65) + 4 * v62 - 27) )
        break;
      v67 = (unsigned __int16 *)((char *)v67 + 1);
      ++v17;
      v62 = v81;
      v65 = v165;
      v66 = v69;
      v13 = v164;
      if ( (unsigned __int64)v69 >= v161 )
        goto LABEL_144;
    }
    v69 = v66;
    v83 = v65;
    v82 = v62;
    v13 = v164;
LABEL_144:
    if ( v83 <= 3 )
    {
      v86 = a2;
      v87 = v154;
      v92 = v163;
      v88 = v162;
      v89 = v151;
    }
    else
    {
      v86 = a2;
      v87 = v154;
      v88 = v162;
      v89 = v151;
      if ( v69 <= v5 || (unsigned __int64)&v69[-v83 + 3] <= v150 )
      {
        v91 = v69;
        v92 = v163;
      }
      else
      {
        v90 = 2 - v83;
        v91 = v69;
        v92 = v163;
        while ( 1 )
        {
          v93 = (unsigned __int8)*--v91;
          if ( v93 != (unsigned __int8)v69[v90] )
            break;
          ++v82;
          if ( v91 > v5 )
          {
            v94 = &v69[v90];
            v69 = v91;
            if ( (unsigned __int64)v94 > v150 )
              continue;
          }
          goto LABEL_155;
        }
        v91 = v69;
      }
LABEL_155:
      v155 = v24;
      v24 = (unsigned int)(v83 - 3);
      v69 = v91;
    }
    v95 = v69 - v5;
    v96 = *(_OWORD **)(v86 + 24);
    if ( (unsigned __int64)v69 > v88 )
    {
      sub_1004DD840(v96, v5, v69);
      v13 = v164;
      goto LABEL_158;
    }
    *v96 = *(_OWORD *)v5;
    v99 = *(_QWORD *)(v86 + 24);
    if ( (unsigned __int64)v95 <= 0x10 )
    {
      *(_QWORD *)(v86 + 24) = v99 + v95;
      v97 = *(_QWORD *)(v86 + 8);
    }
    else
    {
      *(_OWORD *)(v99 + 16) = *((_OWORD *)v5 + 1);
      if ( v95 >= 33 )
      {
        v100 = v99 + v95;
        v101 = (_OWORD *)(v99 + 32);
        v102 = (__int128 *)(v5 + 48);
        do
        {
          *v101 = *(v102 - 1);
          v103 = *v102;
          v102 += 2;
          v101[1] = v103;
          v101 += 2;
        }
        while ( (unsigned __int64)v101 < v100 );
      }
LABEL_158:
      *(_QWORD *)(v86 + 24) += v95;
      v97 = *(_QWORD *)(v86 + 8);
      if ( (unsigned __int64)v95 >= 0x10000 )
      {
        v98 = (unsigned __int64)(v97 - *(_QWORD *)v86) >> 3;
        *(_DWORD *)(v86 + 72) = 1;
        *(_DWORD *)(v86 + 76) = v98;
      }
    }
    *(_WORD *)(v97 + 4) = v95;
    *(_DWORD *)v97 = v83;
    if ( v82 - 3 >= 0x10000 )
    {
      v141 = (unsigned __int64)(v97 - *(_QWORD *)v86) >> 3;
      *(_DWORD *)(v86 + 72) = 2;
      *(_DWORD *)(v86 + 76) = v141;
    }
    *(_WORD *)(v97 + 6) = v82 - 3;
    *(_QWORD *)(v86 + 8) = v97 + 8;
    v6 = v157;
    if ( *(_DWORD *)(v157 + 300) )
    {
      v104 = *(unsigned int *)(v157 + 44);
      v105 = v161 - (v152 + v104);
      if ( (unsigned int)(v105 + 1) < 8 )
        v106 = v105 + 1;
      else
        v106 = 8;
      if ( v161 >= v152 + v104 )
        v107 = v106;
      else
        v107 = 0;
      v108 = (unsigned int)(v107 + v104);
      if ( (unsigned int)v104 < (unsigned int)v108 )
      {
        v109 = *(_QWORD *)(v157 + 112);
        v110 = *(_QWORD *)(v157 + 56);
        v111 = *(_DWORD *)(v157 + 52);
        v112 = *(_QWORD *)(v157 + 96);
        v113 = 56 - v111;
        v114 = 24 - v111;
        do
        {
          if ( v164 == 5 )
          {
            v115 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v152 + v104);
          }
          else
          {
            if ( v164 != 6 )
            {
              LODWORD(v116) = ((-1640531535 * *(_DWORD *)(v152 + v104)) ^ (unsigned int)v112) >> v114;
              goto LABEL_183;
            }
            v115 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v152 + v104);
          }
          v116 = (v115 ^ v112) >> v113;
LABEL_183:
          v117 = (unsigned int)v116 >> 8 << v92;
          _X17 = v109 + 4LL * (unsigned int)v117;
          __asm { PRFM            #0, [X17] }
          if ( v87 > 4 )
          {
            __asm { PRFM            #0, [X17,#0x40] }
            _X16 = v110 + v117;
            __asm { PRFM            #0, [X16] }
            if ( v87 != 5 )
              __asm { PRFM            #0, [X16,#0x20] }
          }
          else
          {
            _X16 = v110 + v117;
            __asm { PRFM            #0, [X16] }
          }
          *(_DWORD *)(v89 + 4 * (v104++ & 7)) = v116;
        }
        while ( v108 != v104 );
      }
      *(_DWORD *)(v157 + 300) = 0;
    }
    v5 = &v69[v82];
    v23 = v155;
    if ( !v155 )
    {
      v17 = &v69[v82];
      v7 = v158;
      v8 = v161;
      v50 = v156;
      continue;
    }
    v8 = v161;
    v7 = v158;
    v50 = v156;
    if ( (unsigned __int64)v5 > v161 )
      goto LABEL_222;
    v126 = v24;
    v127 = v155;
LABEL_192:
    v24 = v127;
    v127 = v126;
    if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v24] )
    {
      v23 = v24;
      v24 = v126;
      goto LABEL_222;
    }
    v128 = v5 + 4;
    v129 = &v5[-(unsigned int)v24 + 4];
    if ( v156 <= (unsigned __int64)(v5 + 4) )
    {
      v132 = (unsigned __int16 *)(v5 + 4);
      v130 = v162;
      goto LABEL_200;
    }
    v130 = v162;
    if ( *(_QWORD *)v129 == *(_QWORD *)v128 )
    {
      v131 = 0;
      v132 = (unsigned __int16 *)(v5 + 12);
      v129 = &v5[-(unsigned int)v24 + 12];
      while ( (unsigned __int64)v132 < v156 )
      {
        v134 = *(_QWORD *)v129;
        v129 += 8;
        v133 = v134;
        v136 = *(_QWORD *)v132;
        v132 += 4;
        v135 = v136;
        v131 += 8;
        if ( v133 != v136 )
        {
          v137 = v131 + (__clz(__rbit64(v135 ^ v133)) >> 3);
          goto LABEL_211;
        }
      }
LABEL_200:
      if ( (unsigned __int64)v132 < v160 && *(_DWORD *)v129 == *(_DWORD *)v132 )
      {
        v129 += 4;
        v132 += 2;
      }
      if ( (unsigned __int64)v132 < v159 && *(unsigned __int16 *)v129 == *v132 )
      {
        v129 += 2;
        ++v132;
      }
      if ( (unsigned __int64)v132 < v158 && *v129 == *(_BYTE *)v132 )
        v132 = (unsigned __int16 *)((char *)v132 + 1);
      v137 = (char *)v132 - v128;
    }
    else
    {
      v137 = __clz(__rbit64(*(_QWORD *)v128 ^ *(_QWORD *)v129)) >> 3;
    }
LABEL_211:
    v138 = *(_OWORD **)(v86 + 24);
    if ( (unsigned __int64)v5 <= v130 )
    {
      *v138 = *(_OWORD *)v5;
    }
    else
    {
      sub_1004DD840(v138, v5, v5);
      v13 = v164;
    }
    v139 = *(_QWORD *)(v86 + 8);
    *(_WORD *)(v139 + 4) = 0;
    *(_DWORD *)v139 = 1;
    if ( v137 + 1 >= 0x10000 )
    {
      v140 = (unsigned __int64)(v139 - *(_QWORD *)v86) >> 3;
      *(_DWORD *)(v86 + 72) = 2;
      *(_DWORD *)(v86 + 76) = v140;
    }
    *(_WORD *)(v139 + 6) = v137 + 1;
    *(_QWORD *)(v86 + 8) = v139 + 8;
    v5 += v137 + 4;
    if ( (_DWORD)v127 )
    {
      v126 = v24;
      v23 = v127;
      v17 = v5;
      if ( (unsigned __int64)v5 > v161 )
        continue;
      goto LABEL_192;
    }
    v23 = 0;
LABEL_222:
    v17 = v5;
  }
  while ( (unsigned __int64)v17 < v8 );
  a3 = v148;
  v16 = v146;
  v15 = v147;
LABEL_225:
  if ( v15 <= v149 )
    v142 = 0;
  else
    v142 = v15;
  if ( v16 <= v149 )
    v143 = 0;
  else
    v143 = v16;
  if ( (_DWORD)v24 )
  {
    v142 = v24;
    v144 = v15 > v149;
  }
  else
  {
    v144 = 0;
  }
  if ( v144 )
    v143 = v15;
  if ( v23 )
    v143 = v23;
  *a3 = v142;
  a3[1] = v143;
  return v7 - (_QWORD)v5;
}
