// _ZSTD_compressBlock_lazy2_dedicatedDictSearch_row @ 0x1004fd9e0
__int64 __fastcall ZSTD_compressBlock_lazy2_dedicatedDictSearch_row(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        char *a4,
        __int64 a5)
{
  char *v5; // x25
  __int64 v7; // x24
  unsigned __int64 v8; // x12
  char *v9; // x23
  unsigned __int64 v10; // x28
  unsigned int v11; // w8
  int v12; // w4
  unsigned int v13; // w20
  unsigned int v14; // w8
  __int64 v15; // x22
  unsigned int v16; // w26
  char **v17; // x8
  __int64 v18; // x9
  char *v19; // x27
  __int64 v20; // x8
  int v21; // w10
  int v22; // w10
  int v23; // w9
  __int64 v24; // x9
  __int64 v25; // x10
  __int64 v26; // x11
  int v27; // w17
  __int64 v28; // x15
  char v29; // w16
  char v30; // w17
  unsigned __int64 v31; // x1
  unsigned __int64 v32; // x1
  __int64 v33; // x2
  __int64 v46; // x8
  char *v47; // x9
  char *v48; // x3
  unsigned __int64 v49; // x19
  unsigned __int64 v50; // x0
  unsigned __int64 v51; // x24
  unsigned __int64 v52; // x8
  bool v53; // cc
  __int64 v54; // x19
  char *v55; // x21
  char *v56; // x26
  unsigned __int64 v57; // x20
  __int64 v58; // x8
  char *v59; // x9
  int v60; // w20
  char *v61; // x3
  unsigned __int64 v62; // x0
  unsigned __int64 v63; // x0
  __int64 v64; // x8
  char *v65; // x9
  int v66; // w20
  char *v67; // x3
  unsigned __int64 v68; // x0
  unsigned int v69; // w9
  unsigned __int64 v70; // x0
  unsigned int v71; // w9
  unsigned __int64 v72; // x8
  char *v73; // x10
  char *v74; // x9
  unsigned __int8 *v75; // x10
  unsigned __int8 *v76; // x11
  __int64 v77; // x19
  _OWORD *v78; // x0
  char v79; // w1
  __int64 v80; // x8
  __int64 v81; // x5
  unsigned __int64 v82; // x9
  __int64 v83; // x9
  unsigned __int64 v84; // x8
  _OWORD *v85; // x9
  __int128 *v86; // x10
  __int128 v87; // t1
  __int64 v88; // x8
  int v89; // w10
  int v90; // w10
  int v91; // w9
  __int64 v92; // x9
  __int64 v93; // x10
  __int64 v94; // x11
  int v95; // w14
  __int64 v96; // x12
  char v97; // w13
  char v98; // w14
  unsigned __int64 v99; // x15
  unsigned __int64 v100; // x15
  __int64 v101; // x16
  __int64 v110; // x0
  __int64 v111; // x19
  __int64 v112; // x8
  char *v113; // x9
  char *v114; // x9
  char *v115; // x3
  __int64 v116; // x26
  _OWORD *v117; // x0
  __int64 v118; // x8
  unsigned __int64 v119; // x10
  unsigned __int64 v120; // x10
  unsigned __int64 v123; // [xsp+8h] [xbp-D8h]
  __int64 v124; // [xsp+10h] [xbp-D0h]
  unsigned int v125; // [xsp+1Ch] [xbp-C4h]
  __int64 v126; // [xsp+20h] [xbp-C0h]
  unsigned int v127; // [xsp+2Ch] [xbp-B4h]
  unsigned __int64 v128; // [xsp+38h] [xbp-A8h]
  char *v129; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v130; // [xsp+48h] [xbp-98h]
  unsigned int v131; // [xsp+50h] [xbp-90h]
  unsigned int v132; // [xsp+5Ch] [xbp-84h]
  char *v134; // [xsp+68h] [xbp-78h]
  int v135; // [xsp+70h] [xbp-70h]
  unsigned int v136; // [xsp+74h] [xbp-6Ch]
  unsigned __int64 v137; // [xsp+78h] [xbp-68h]
  char *v138; // [xsp+80h] [xbp-60h]
  __int64 v139; // [xsp+88h] [xbp-58h] BYREF

  v5 = a4;
  v7 = a1;
  v138 = &a4[a5];
  v8 = (unsigned __int64)&a4[a5 - 16];
  v9 = *(char **)(a1 + 8);
  v10 = *(unsigned int *)(a1 + 24);
  v11 = *(_DWORD *)(a1 + 272);
  if ( v11 >= 6 )
    v11 = 6;
  if ( v11 <= 4 )
    v12 = 4;
  else
    v12 = v11;
  v13 = *(_DWORD *)(a1 + 268);
  if ( v13 >= 6 )
    v14 = 6;
  else
    v14 = *(_DWORD *)(a1 + 268);
  if ( v14 <= 4 )
    v14 = 4;
  v136 = v14;
  v15 = *a3;
  v16 = a3[1];
  v17 = *(char ***)(a1 + 248);
  v18 = *((unsigned int *)v17 + 6);
  v134 = v17[1];
  v129 = *v17;
  v130 = (unsigned __int64)&v9[v10];
  v123 = (unsigned __int64)&v134[v18];
  if ( (_DWORD)a4 - ((_DWORD)v9 + (_DWORD)v10) - ((_DWORD)v134 + (_DWORD)v18) + (unsigned int)*v17 )
    v19 = a4;
  else
    v19 = a4 + 1;
  *(_DWORD *)(a1 + 300) = 0;
  v20 = *(unsigned int *)(a1 + 44);
  v21 = v8 - ((_DWORD)v9 + v20);
  if ( (unsigned int)(v21 + 1) < 8 )
    v22 = v21 + 1;
  else
    v22 = 8;
  v137 = v8;
  if ( v8 >= (unsigned __int64)&v9[v20] )
    v23 = v22;
  else
    v23 = 0;
  v24 = (unsigned int)(v23 + v20);
  if ( (unsigned int)v20 < (unsigned int)v24 )
  {
    v25 = *(_QWORD *)(a1 + 112);
    v26 = *(_QWORD *)(a1 + 56);
    v27 = *(_DWORD *)(a1 + 52);
    v28 = *(_QWORD *)(a1 + 96);
    v29 = 56 - v27;
    v30 = 24 - v27;
    do
    {
      if ( v12 == 5 )
      {
        v31 = 0xCF1BBCDCBB000000LL * *(_QWORD *)&v9[v20];
      }
      else
      {
        if ( v12 != 6 )
        {
          LODWORD(v32) = ((-1640531535 * *(_DWORD *)&v9[v20]) ^ (unsigned int)v28) >> v30;
          goto LABEL_28;
        }
        v31 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)&v9[v20];
      }
      v32 = (v31 ^ v28) >> v29;
LABEL_28:
      v33 = (unsigned int)v32 >> 8 << v136;
      _X3 = v25 + 4LL * (unsigned int)v33;
      __asm { PRFM            #0, [X3] }
      if ( v13 > 4 )
      {
        __asm { PRFM            #0, [X3,#0x40] }
        _X2 = v26 + v33;
        __asm { PRFM            #0, [X2] }
        if ( v13 != 5 )
          __asm { PRFM            #0, [X2,#0x20] }
      }
      else
      {
        _X2 = v26 + v33;
        __asm { PRFM            #0, [X2] }
      }
      *(_DWORD *)(a1 + 64 + 4 * (v20++ & 7)) = v32;
    }
    while ( v24 != v20 );
  }
  if ( (unsigned __int64)v19 < v8 )
  {
    v135 = v12;
    v124 = a1 + 64;
    v132 = v10 + (_DWORD)v134 - (_DWORD)v129;
    v128 = (unsigned __int64)(v138 - 32);
    v126 = a2;
    v131 = v10;
    v125 = v13;
    while ( 1 )
    {
      v46 = (unsigned int)((_DWORD)v19 - (_DWORD)v9 - v15 + 1);
      v47 = &v134[(unsigned int)v46 - v132];
      if ( (unsigned int)v46 >= (unsigned int)v10 )
        v47 = &v9[v46];
      if ( (unsigned int)(v46 - v10) <= 0xFFFFFFFC && *(_DWORD *)v47 == *(_DWORD *)(v19 + 1) )
      {
        v48 = (unsigned int)v46 >= (unsigned int)v10 ? v138 : v129;
        v49 = sub_1004ECFC8(v19 + 5, v47 + 4, v138, v48, v130) + 4;
      }
      else
      {
        v49 = 0;
      }
      v139 = 999999999;
      if ( v135 == 6 )
      {
        if ( v136 == 6 )
          v50 = sub_100513774(v7, v19, v138, &v139);
        else
          v50 = v136 == 5 ? sub_100513004(v7, v19, v138, &v139) : sub_1005128AC(v7, v19, v138, &v139);
      }
      else if ( v135 == 5 )
      {
        if ( v136 == 6 )
          v50 = sub_100512130(v7, v19, v138, &v139);
        else
          v50 = v136 == 5 ? sub_1005119C0(v7, v19, v138, &v139) : sub_100511268(v7, v19, v138, &v139);
      }
      else if ( v136 == 6 )
      {
        v50 = sub_100510AF0(v7, v19, v138, &v139);
      }
      else
      {
        v50 = v136 == 5 ? sub_100510384(v7, v19, v138, &v139) : sub_10050FC30(v7, v19, v138, &v139);
      }
      v51 = v50 <= v49 ? v49 : v50;
      if ( v51 >= 4 )
        break;
      v52 = v19 - v5;
      v19 += ((unsigned __int64)(v19 - v5) >> 8) + 1;
      v7 = a1;
      *(_DWORD *)(a1 + 300) = v52 > 0x7FF;
LABEL_205:
      if ( (unsigned __int64)v19 >= v137 )
        goto LABEL_206;
    }
    v127 = v16;
    v53 = v50 > v49;
    if ( v50 <= v49 )
      v54 = 1;
    else
      v54 = v139;
    if ( v53 )
      v55 = v19;
    else
      v55 = v19 + 1;
    v56 = v55;
    v57 = v54;
    v10 = v51;
    if ( (unsigned __int64)v19 < v137 )
    {
      while ( 1 )
      {
        v56 = v19 + 1;
        v58 = (unsigned int)((_DWORD)v19 + 1 - (_DWORD)v9 - v15);
        v59 = &v134[(unsigned int)v58 - v132];
        if ( (unsigned int)v58 >= v131 )
          v59 = &v9[v58];
        if ( (unsigned int)v58 - v131 <= 0xFFFFFFFC )
        {
          v60 = v135;
          if ( *(_DWORD *)v59 == *(_DWORD *)v56 )
          {
            v61 = (unsigned int)v58 >= v131 ? v138 : v129;
            v62 = sub_1004ECFC8(v19 + 5, v59 + 4, v138, v61, v130);
            if ( v62 <= 0xFFFFFFFFFFFFFFFBLL && 3 * ((int)v62 + 4) > (int)(__clz(v54) + 3 * v51 - 30) )
            {
              v55 = v19 + 1;
              v54 = 1;
              v51 = v62 + 4;
            }
          }
        }
        else
        {
          v60 = v135;
        }
        v139 = 999999999;
        if ( v60 == 6 )
        {
          if ( v136 == 6 )
          {
            v63 = sub_100513774(a1, v19 + 1, v138, &v139);
          }
          else if ( v136 == 5 )
          {
            v63 = sub_100513004(a1, v19 + 1, v138, &v139);
          }
          else
          {
            v63 = sub_1005128AC(a1, v19 + 1, v138, &v139);
          }
        }
        else if ( v60 == 5 )
        {
          if ( v136 == 6 )
          {
            v63 = sub_100512130(a1, v19 + 1, v138, &v139);
          }
          else if ( v136 == 5 )
          {
            v63 = sub_1005119C0(a1, v19 + 1, v138, &v139);
          }
          else
          {
            v63 = sub_100511268(a1, v19 + 1, v138, &v139);
          }
        }
        else if ( v136 == 6 )
        {
          v63 = sub_100510AF0(a1, v19 + 1, v138, &v139);
        }
        else if ( v136 == 5 )
        {
          v63 = sub_100510384(a1, v19 + 1, v138, &v139);
        }
        else
        {
          v63 = sub_10050FC30(a1, v19 + 1, v138, &v139);
        }
        v10 = v63;
        if ( v63 >= 4 )
        {
          v57 = v139;
          if ( (int)(__clz(v139) + 4 * v63 - 31) > (int)(__clz(v54) + 4 * v51 - 27) )
            goto LABEL_135;
        }
        if ( (unsigned __int64)v56 >= v137 )
          goto LABEL_137;
        v56 = v19 + 2;
        v64 = (unsigned int)((_DWORD)v19 + 2 - (_DWORD)v9 - v15);
        v65 = &v134[(unsigned int)v64 - v132];
        if ( (unsigned int)v64 >= v131 )
          v65 = &v9[v64];
        if ( (unsigned int)v64 - v131 > 0xFFFFFFFC )
          break;
        v66 = v135;
        if ( *(_DWORD *)v65 != *(_DWORD *)v56 )
          goto LABEL_115;
        v67 = (unsigned int)v64 >= v131 ? v138 : v129;
        v68 = sub_1004ECFC8(v19 + 6, v65 + 4, v138, v67, v130);
        if ( v68 > 0xFFFFFFFFFFFFFFFBLL )
          goto LABEL_115;
        v69 = v136;
        if ( (int)(__clz(v54) + 4 * v51 - 30) < 4 * ((int)v68 + 4) )
        {
          v55 = v19 + 2;
          v54 = 1;
          v51 = v68 + 4;
        }
LABEL_116:
        v139 = 999999999;
        if ( v66 == 6 )
        {
          if ( v69 == 6 )
          {
            v70 = sub_100513774(a1, v19 + 2, v138, &v139);
          }
          else if ( v69 == 5 )
          {
            v70 = sub_100513004(a1, v19 + 2, v138, &v139);
          }
          else
          {
            v70 = sub_1005128AC(a1, v19 + 2, v138, &v139);
          }
        }
        else if ( v66 == 5 )
        {
          if ( v69 == 6 )
          {
            v70 = sub_100512130(a1, v19 + 2, v138, &v139);
          }
          else if ( v69 == 5 )
          {
            v70 = sub_1005119C0(a1, v19 + 2, v138, &v139);
          }
          else
          {
            v70 = sub_100511268(a1, v19 + 2, v138, &v139);
          }
        }
        else if ( v69 == 6 )
        {
          v70 = sub_100510AF0(a1, v19 + 2, v138, &v139);
        }
        else if ( v69 == 5 )
        {
          v70 = sub_100510384(a1, v19 + 2, v138, &v139);
        }
        else
        {
          v70 = sub_10050FC30(a1, v19 + 2, v138, &v139);
        }
        v10 = v70;
        if ( v70 < 4 || (v57 = v139, (int)(__clz(v139) + 4 * v70 - 31) <= (int)(__clz(v54) + 4 * v51 - 24)) )
        {
LABEL_137:
          v56 = v55;
          v57 = v54;
          v10 = v51;
          goto LABEL_138;
        }
LABEL_135:
        v19 = v56;
        v51 = v10;
        v54 = v57;
        v55 = v56;
        if ( (unsigned __int64)v56 >= v137 )
          goto LABEL_138;
      }
      v66 = v135;
LABEL_115:
      v69 = v136;
      goto LABEL_116;
    }
LABEL_138:
    if ( v57 <= 3 )
    {
      v7 = a1;
    }
    else
    {
      v71 = (_DWORD)v56 - (v57 + (_DWORD)v9) + 3;
      v72 = v130;
      if ( v131 > v71 )
        v72 = v123;
      v73 = &v134[-v132];
      if ( v131 <= (int)v56 - ((int)v57 + (int)v9) + 3 )
        v73 = v9;
      if ( v56 <= v5 || (unsigned __int64)&v73[v71] <= v72 )
      {
        v7 = a1;
      }
      else
      {
        v74 = &v73[v71 - 1];
        v75 = (unsigned __int8 *)(v56 - 1);
        v7 = a1;
        while ( *v75 == (unsigned __int8)*v74 )
        {
          ++v10;
          v76 = v75 - 1;
          if ( v75 > (unsigned __int8 *)v5 )
          {
            --v75;
            v53 = (unsigned __int64)v74-- > v72;
            if ( v53 )
              continue;
          }
          v56 = (char *)(v76 + 1);
          goto LABEL_153;
        }
        v56 = (char *)(v75 + 1);
      }
LABEL_153:
      v127 = v15;
      v15 = (unsigned int)(v57 - 3);
    }
    v77 = v56 - v5;
    v78 = *(_OWORD **)(v126 + 24);
    if ( (unsigned __int64)v56 <= v128 )
    {
      *v78 = *(_OWORD *)v5;
      v83 = *(_QWORD *)(v126 + 24);
      v79 = v136;
      if ( (unsigned __int64)v77 <= 0x10 )
      {
        *(_QWORD *)(v126 + 24) = v83 + v77;
        v80 = *(_QWORD *)(v126 + 8);
        v81 = v124;
        goto LABEL_164;
      }
      *(_OWORD *)(v83 + 16) = *((_OWORD *)v5 + 1);
      if ( v77 >= 33 )
      {
        v84 = v83 + v77;
        v85 = (_OWORD *)(v83 + 32);
        v86 = (__int128 *)(v5 + 48);
        do
        {
          *v85 = *(v86 - 1);
          v87 = *v86;
          v86 += 2;
          v85[1] = v87;
          v85 += 2;
        }
        while ( (unsigned __int64)v85 < v84 );
      }
    }
    else
    {
      sub_1004DD840(v78, v5, v56);
      v79 = v136;
    }
    *(_QWORD *)(v126 + 24) += v77;
    v80 = *(_QWORD *)(v126 + 8);
    v81 = v124;
    if ( (unsigned __int64)v77 >= 0x10000 )
    {
      v82 = (unsigned __int64)(v80 - *(_QWORD *)v126) >> 3;
      *(_DWORD *)(v126 + 72) = 1;
      *(_DWORD *)(v126 + 76) = v82;
    }
LABEL_164:
    *(_WORD *)(v80 + 4) = v77;
    *(_DWORD *)v80 = v57;
    if ( v10 - 3 >= 0x10000 )
    {
      v120 = (unsigned __int64)(v80 - *(_QWORD *)v126) >> 3;
      *(_DWORD *)(v126 + 72) = 2;
      *(_DWORD *)(v126 + 76) = v120;
    }
    *(_WORD *)(v80 + 6) = v10 - 3;
    *(_QWORD *)(v126 + 8) = v80 + 8;
    if ( *(_DWORD *)(v7 + 300) )
    {
      v88 = *(unsigned int *)(v7 + 44);
      v89 = v137 - ((_DWORD)v9 + v88);
      if ( (unsigned int)(v89 + 1) < 8 )
        v90 = v89 + 1;
      else
        v90 = 8;
      if ( v137 >= (unsigned __int64)&v9[v88] )
        v91 = v90;
      else
        v91 = 0;
      v92 = (unsigned int)(v91 + v88);
      if ( (unsigned int)v88 < (unsigned int)v92 )
      {
        v93 = *(_QWORD *)(v7 + 112);
        v94 = *(_QWORD *)(v7 + 56);
        v95 = *(_DWORD *)(v7 + 52);
        v96 = *(_QWORD *)(v7 + 96);
        v97 = 56 - v95;
        v98 = 24 - v95;
        do
        {
          if ( v135 == 5 )
          {
            v99 = 0xCF1BBCDCBB000000LL * *(_QWORD *)&v9[v88];
          }
          else
          {
            if ( v135 != 6 )
            {
              LODWORD(v100) = ((-1640531535 * *(_DWORD *)&v9[v88]) ^ (unsigned int)v96) >> v98;
              goto LABEL_181;
            }
            v99 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)&v9[v88];
          }
          v100 = (v99 ^ v96) >> v97;
LABEL_181:
          v101 = (unsigned int)v100 >> 8 << v79;
          _X17 = v93 + 4LL * (unsigned int)v101;
          __asm { PRFM            #0, [X17] }
          if ( v125 > 4 )
          {
            __asm { PRFM            #0, [X17,#0x40] }
            _X16 = v94 + v101;
            __asm { PRFM            #0, [X16] }
            if ( v125 != 5 )
              __asm { PRFM            #0, [X16,#0x20] }
          }
          else
          {
            _X16 = v94 + v101;
            __asm { PRFM            #0, [X16] }
          }
          *(_DWORD *)(v81 + 4 * (v88++ & 7)) = v100;
        }
        while ( v92 != v88 );
      }
      *(_DWORD *)(v7 + 300) = 0;
    }
    v5 = &v56[v10];
    if ( (unsigned __int64)&v56[v10] <= v137 )
    {
      v110 = v15;
      v111 = v127;
      LODWORD(v10) = v131;
      while ( 1 )
      {
        v15 = v111;
        v111 = v110;
        v112 = (unsigned int)((_DWORD)v5 - (_DWORD)v9 - v15);
        v113 = &v134[-v132];
        if ( (unsigned int)v112 >= v131 )
          v113 = v9;
        if ( (unsigned int)v112 - v131 > 0xFFFFFFFC )
          break;
        v114 = &v113[v112];
        if ( *(_DWORD *)v114 != *(_DWORD *)v5 )
          break;
        if ( (unsigned int)v112 >= v131 )
          v115 = v138;
        else
          v115 = v129;
        v116 = sub_1004ECFC8(v5 + 4, v114 + 4, v138, v115, v130);
        v117 = *(_OWORD **)(v126 + 24);
        if ( (unsigned __int64)v5 <= v128 )
          *v117 = *(_OWORD *)v5;
        else
          sub_1004DD840(v117, v5, v5);
        v118 = *(_QWORD *)(v126 + 8);
        *(_WORD *)(v118 + 4) = 0;
        *(_DWORD *)v118 = 1;
        if ( (unsigned __int64)(v116 + 1) >= 0x10000 )
        {
          v119 = (unsigned __int64)(v118 - *(_QWORD *)v126) >> 3;
          *(_DWORD *)(v126 + 72) = 2;
          *(_DWORD *)(v126 + 76) = v119;
        }
        *(_WORD *)(v118 + 6) = v116 + 1;
        v5 += v116 + 4;
        *(_QWORD *)(v126 + 8) = v118 + 8;
        v110 = v15;
        v16 = v111;
        v19 = v5;
        if ( (unsigned __int64)v5 > v137 )
          goto LABEL_205;
      }
      v16 = v15;
      v15 = v110;
      v19 = v5;
    }
    else
    {
      v19 = &v56[v10];
      LODWORD(v10) = v131;
      v16 = v127;
    }
    goto LABEL_205;
  }
LABEL_206:
  *a3 = v15;
  a3[1] = v16;
  return v138 - v5;
}
