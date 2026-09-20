// _ZSTD_compressBlock_lazy_extDict_row @ 0x100500a40
__int64 __fastcall ZSTD_compressBlock_lazy_extDict_row(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        _OWORD *a4,
        __int64 a5)
{
  _OWORD *v5; // x25
  char *v7; // x28
  unsigned __int64 v8; // x14
  __int64 v9; // x23
  __int64 v10; // x27
  __int64 v11; // x9
  int v12; // w8
  unsigned int v13; // w10
  int v14; // w19
  unsigned int v15; // w10
  int v16; // w6
  __int64 v17; // x24
  _OWORD *v18; // x26
  __int64 v19; // x10
  int v20; // w12
  int v21; // w12
  int v22; // w11
  __int64 v23; // x11
  __int64 v24; // x12
  __int64 v25; // x13
  int v26; // w16
  __int64 v27; // x14
  char v28; // w15
  char v29; // w16
  __int64 v30; // x0
  unsigned int v31; // w2
  unsigned __int64 v32; // x0
  __int64 v33; // x3
  int v45; // w10
  int v46; // w11
  __int64 v48; // x8
  __int64 v49; // x9
  bool v50; // cc
  _DWORD *v51; // x9
  char *v52; // x3
  __int64 v53; // x0
  unsigned __int64 v54; // x21
  unsigned __int64 v55; // x0
  unsigned __int64 v56; // x20
  unsigned __int64 v57; // x8
  bool v58; // cc
  unsigned __int64 v59; // x21
  unsigned __int64 v60; // x27
  __int64 v61; // x23
  _DWORD *v62; // x28
  int v64; // w11
  __int64 v65; // x8
  __int64 v66; // x9
  _DWORD *v68; // x9
  char *v69; // x3
  unsigned __int64 v70; // x0
  __int64 v71; // x1
  unsigned __int64 v72; // x0
  __int64 v73; // x9
  unsigned int v74; // w10
  unsigned __int64 v75; // x8
  __int64 v76; // x11
  unsigned __int8 *v77; // x10
  unsigned __int8 *v78; // x9
  unsigned __int8 *v79; // x11
  __int64 v80; // x23
  _OWORD *v81; // x0
  __int64 v82; // x4
  __int64 v83; // x8
  unsigned int v84; // w3
  unsigned __int64 v85; // x9
  __int64 v86; // x9
  unsigned __int64 v87; // x8
  _OWORD *v88; // x9
  __int128 *v89; // x10
  __int128 v90; // t1
  __int64 v91; // x8
  int v92; // w10
  int v93; // w10
  int v94; // w9
  __int64 v95; // x9
  __int64 v96; // x10
  __int64 v97; // x11
  int v98; // w14
  __int64 v99; // x12
  char v100; // w13
  char v101; // w14
  unsigned __int64 v102; // x15
  unsigned __int64 v103; // x15
  __int64 v104; // x16
  unsigned int v113; // w9
  __int64 v114; // x0
  __int64 v115; // x20
  int v116; // w10
  int v117; // w11
  __int64 v119; // x8
  __int64 v120; // x9
  _DWORD *v122; // x9
  char *v123; // x3
  __int64 v124; // x26
  _OWORD *v125; // x0
  __int64 v126; // x8
  unsigned __int64 v127; // x10
  unsigned __int64 v128; // x10
  int v131; // [xsp+14h] [xbp-FCh]
  int v132; // [xsp+18h] [xbp-F8h]
  int v133; // [xsp+1Ch] [xbp-F4h]
  unsigned __int64 v134; // [xsp+20h] [xbp-F0h]
  unsigned int v136; // [xsp+3Ch] [xbp-D4h]
  int v137; // [xsp+50h] [xbp-C0h]
  unsigned int v138; // [xsp+64h] [xbp-ACh]
  __int64 v139; // [xsp+68h] [xbp-A8h]
  unsigned __int64 v140; // [xsp+70h] [xbp-A0h]
  __int64 v141; // [xsp+78h] [xbp-98h]
  char *v142; // [xsp+80h] [xbp-90h]
  char *v143; // [xsp+88h] [xbp-88h]
  unsigned __int64 v144; // [xsp+90h] [xbp-80h]
  unsigned int v145; // [xsp+98h] [xbp-78h]
  int v146; // [xsp+9Ch] [xbp-74h]
  unsigned __int64 v147; // [xsp+A0h] [xbp-70h]
  __int64 v148; // [xsp+A8h] [xbp-68h]
  unsigned int v149[4]; // [xsp+B0h] [xbp-60h] BYREF

  v5 = a4;
  v7 = (char *)a4 + a5;
  v8 = (unsigned __int64)a4 + a5 - 16;
  v9 = *(_QWORD *)(a1 + 8);
  v10 = *(_QWORD *)(a1 + 16);
  v11 = *(unsigned int *)(a1 + 28);
  v148 = *(unsigned int *)(a1 + 24);
  v12 = *(_DWORD *)(a1 + 256);
  v13 = *(_DWORD *)(a1 + 272);
  if ( v13 >= 6 )
    v13 = 6;
  if ( v13 <= 4 )
    v14 = 4;
  else
    v14 = v13;
  v15 = *(_DWORD *)(a1 + 268);
  v136 = v15;
  if ( v15 >= 6 )
    v15 = 6;
  if ( v15 <= 4 )
    v16 = 4;
  else
    v16 = v15;
  v17 = *a3;
  v138 = a3[1];
  *(_DWORD *)(a1 + 300) = 0;
  v144 = v9 + v148;
  if ( (_OWORD *)(v9 + v148) == a4 )
    v18 = (_OWORD *)((char *)a4 + 1);
  else
    v18 = a4;
  v19 = *(unsigned int *)(a1 + 44);
  v20 = v8 - (v9 + v19);
  if ( (unsigned int)(v20 + 1) < 8 )
    v21 = v20 + 1;
  else
    v21 = 8;
  v147 = (unsigned __int64)a4 + a5 - 16;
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
      if ( v14 == 5 )
      {
        v30 = *(_QWORD *)(v9 + v19);
        v31 = -1157627904;
      }
      else
      {
        if ( v14 != 6 )
        {
          LODWORD(v32) = ((-1640531535 * *(_DWORD *)(v9 + v19)) ^ (unsigned int)v27) >> v29;
          goto LABEL_28;
        }
        v30 = *(_QWORD *)(v9 + v19);
        v31 = -1080360960;
      }
      v32 = ((v30 * (v31 | 0xCF1BBCDC00000000LL)) ^ v27) >> v28;
LABEL_28:
      v33 = (unsigned int)v32 >> 8 << v16;
      _X2 = v24 + 4LL * (unsigned int)v33;
      __asm { PRFM            #0, [X2] }
      if ( v136 > 4 )
      {
        __asm { PRFM            #0, [X2,#0x40] }
        _X2 = v25 + v33;
        __asm { PRFM            #0, [X2] }
        if ( v136 != 5 )
          __asm { PRFM            #0, [X2,#0x20] }
      }
      else
      {
        _X2 = v25 + v33;
        __asm { PRFM            #0, [X2] }
      }
      *(_DWORD *)(a1 + 64 + 4 * (v19++ & 7)) = v32;
    }
    while ( v23 != v19 );
  }
  if ( (unsigned __int64)v18 < v147 )
  {
    v142 = (char *)(v10 + v148);
    v134 = v10 + v11;
    v140 = (unsigned __int64)(v7 - 32);
    v145 = 1 << v12;
    v133 = 1 - v9 - (1 << v12);
    v132 = 1 - v9;
    v131 = 1 - (v148 + v9);
    v146 = v16;
    v143 = v7;
    v141 = v9;
    v139 = v10;
    do
    {
      v45 = (_DWORD)v18 - v9 + 1;
      v46 = v45 - v145;
      if ( v45 - *(_DWORD *)(a1 + 28) <= v145 || *(_DWORD *)(a1 + 40) != 0 )
        v46 = *(_DWORD *)(a1 + 28);
      v48 = (unsigned int)(v45 - v17);
      if ( (unsigned int)v48 >= (unsigned int)v148 )
        v49 = v9;
      else
        v49 = v10;
      v50 = (unsigned int)v17 > v45 - v46 || (unsigned int)(v48 - v148) > 0xFFFFFFFC;
      if ( v50 || (v51 = (_DWORD *)(v49 + v48), *(_DWORD *)((char *)v18 + 1) != *v51) )
      {
        v54 = 0;
      }
      else
      {
        if ( (unsigned int)v48 >= (unsigned int)v148 )
          v52 = v7;
        else
          v52 = v142;
        v53 = sub_1004ECFC8((char *)v18 + 5, v51 + 1, v7, v52, v144);
        v16 = v146;
        v54 = v53 + 4;
      }
      *(_QWORD *)v149 = 999999999;
      if ( v14 == 6 )
      {
        if ( v16 == 6 )
        {
          v55 = sub_10050A0D4(a1, v18, v7, v149);
        }
        else if ( v16 == 5 )
        {
          v55 = sub_100509B00(a1, v18, v7, v149);
        }
        else
        {
          v55 = sub_100509544(a1, v18, v7, v149);
        }
      }
      else if ( v14 == 5 )
      {
        if ( v16 == 6 )
        {
          v55 = sub_100508F5C(a1, v18, v7, v149);
        }
        else if ( v16 == 5 )
        {
          v55 = sub_100508988(a1, v18, v7, v149);
        }
        else
        {
          v55 = sub_1005083CC(a1, v18, v7, v149);
        }
      }
      else if ( v16 == 6 )
      {
        v55 = sub_100507DE8(a1, v18, v7, v149);
      }
      else if ( v16 == 5 )
      {
        v55 = sub_100507818(a1, v18, v7, v149);
      }
      else
      {
        v55 = sub_100507260(a1, v18, v7, v149);
      }
      if ( v55 <= v54 )
        v56 = v54;
      else
        v56 = v55;
      if ( v56 < 4 )
      {
        v57 = (char *)v18 - (char *)v5;
        v18 = (_OWORD *)((char *)v18 + ((unsigned __int64)((char *)v18 - (char *)v5) >> 8) + 1);
        *(_DWORD *)(a1 + 300) = v57 > 0x8FF;
        v9 = v141;
        v16 = v146;
        goto LABEL_175;
      }
      v58 = v55 > v54;
      if ( v55 <= v54 )
        v59 = 1;
      else
        v59 = *(_QWORD *)v149;
      if ( v58 )
        v60 = (unsigned __int64)v18;
      else
        v60 = (unsigned __int64)v18 + 1;
      v16 = v146;
      if ( (unsigned __int64)v18 < v147 )
      {
        v61 = 0;
        v137 = v132 + (_DWORD)v18;
        while ( 1 )
        {
          v62 = (_DWORD *)((char *)v18 + v61 + 1);
          if ( v59 )
          {
            if ( v137 + (int)v61 - *(_DWORD *)(a1 + 28) > v145 && *(_DWORD *)(a1 + 40) == 0 )
              v64 = v133 + (_DWORD)v18 + v61;
            else
              v64 = *(_DWORD *)(a1 + 28);
            v65 = (unsigned int)(v132 + (_DWORD)v18 - v17 + v61);
            v66 = v141;
            if ( (unsigned int)v65 < (unsigned int)v148 )
              v66 = v139;
            if ( (unsigned int)v17 <= v137 + (int)v61 - v64
              && (unsigned int)(v131 + (_DWORD)v18 - v17 + v61) <= 0xFFFFFFFC )
            {
              v68 = (_DWORD *)(v66 + v65);
              if ( *v62 == *v68 )
              {
                if ( (unsigned int)v65 >= (unsigned int)v148 )
                  v69 = v143;
                else
                  v69 = v142;
                v70 = sub_1004ECFC8((char *)v18 + v61 + 5, v68 + 1, v143, v69, v144);
                if ( v70 > 0xFFFFFFFFFFFFFFFBLL )
                {
                  v16 = v146;
                }
                else
                {
                  v16 = v146;
                  if ( 3 * ((int)v70 + 4) > (int)(__clz(v59) + 3 * v56 - 30) )
                  {
                    v60 = (unsigned __int64)v18 + v61 + 1;
                    v59 = 1;
                    v56 = v70 + 4;
                  }
                }
              }
            }
          }
          *(_QWORD *)v149 = 999999999;
          v71 = (__int64)v18 + v61 + 1;
          if ( v14 == 6 )
          {
            if ( v16 == 6 )
              v72 = sub_10050A0D4(a1, v71, v143, v149);
            else
              v72 = v16 == 5 ? sub_100509B00(a1, v71, v143, v149) : sub_100509544(a1, v71, v143, v149);
          }
          else if ( v14 == 5 )
          {
            if ( v16 == 6 )
              v72 = sub_100508F5C(a1, v71, v143, v149);
            else
              v72 = v16 == 5 ? sub_100508988(a1, v71, v143, v149) : sub_1005083CC(a1, v71, v143, v149);
          }
          else if ( v16 == 6 )
          {
            v72 = sub_100507DE8(a1, v71, v143, v149);
          }
          else
          {
            v72 = v16 == 5 ? sub_100507818(a1, v71, v143, v149) : sub_100507260(a1, v71, v143, v149);
          }
          v16 = v146;
          if ( v72 < 4 || (int)(__clz(v149[0]) + 4 * v72 - 31) <= (int)(__clz(v59) + 4 * v56 - 27) )
            break;
          ++v61;
          v56 = v72;
          v59 = *(_QWORD *)v149;
          v60 = (unsigned __int64)v62;
          if ( (unsigned __int64)v18 + v61 >= v147 )
          {
            v60 = (unsigned __int64)v18 + v61;
            v59 = *(_QWORD *)v149;
            v56 = v72;
            break;
          }
        }
        v7 = v143;
      }
      v73 = v141;
      if ( v59 > 3 )
      {
        v74 = v60 - (v59 + v141) + 3;
        if ( (unsigned int)v148 > v74 )
          v73 = v139;
        v75 = v144;
        if ( (unsigned int)v148 > v74 )
          v75 = v134;
        if ( v60 > (unsigned __int64)v5 && v73 + (unsigned __int64)v74 > v75 )
        {
          v76 = v74;
          v77 = (unsigned __int8 *)(v60 - 1);
          v78 = (unsigned __int8 *)(v73 + v76 - 1);
          while ( *v77 == *v78 )
          {
            ++v56;
            v79 = v77 - 1;
            if ( v77 > (unsigned __int8 *)v5 )
            {
              --v77;
              v50 = (unsigned __int64)v78-- > v75;
              if ( v50 )
                continue;
            }
            v60 = (unsigned __int64)(v79 + 1);
            goto LABEL_139;
          }
          v60 = (unsigned __int64)(v77 + 1);
        }
LABEL_139:
        v138 = v17;
        v17 = (unsigned int)(v59 - 3);
      }
      v80 = v60 - (_QWORD)v5;
      v81 = *(_OWORD **)(a2 + 24);
      if ( v60 <= v140 )
      {
        *v81 = *v5;
        v86 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v80 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v86 + v80;
          v83 = *(_QWORD *)(a2 + 8);
          v84 = v136;
          v82 = a1 + 64;
          goto LABEL_150;
        }
        *(_OWORD *)(v86 + 16) = v5[1];
        if ( v80 >= 33 )
        {
          v87 = v86 + v80;
          v88 = (_OWORD *)(v86 + 32);
          v89 = v5 + 3;
          do
          {
            *v88 = *(v89 - 1);
            v90 = *v89;
            v89 += 2;
            v88[1] = v90;
            v88 += 2;
          }
          while ( (unsigned __int64)v88 < v87 );
        }
      }
      else
      {
        sub_1004DD840(v81, v5, v60);
        v16 = v146;
      }
      v82 = a1 + 64;
      *(_QWORD *)(a2 + 24) += v80;
      v83 = *(_QWORD *)(a2 + 8);
      v84 = v136;
      if ( (unsigned __int64)v80 >= 0x10000 )
      {
        v85 = (unsigned __int64)(v83 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v85;
      }
LABEL_150:
      *(_WORD *)(v83 + 4) = v80;
      *(_DWORD *)v83 = v59;
      if ( v56 - 3 >= 0x10000 )
      {
        v128 = (unsigned __int64)(v83 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v128;
      }
      *(_WORD *)(v83 + 6) = v56 - 3;
      *(_QWORD *)(a2 + 8) = v83 + 8;
      v9 = v141;
      if ( *(_DWORD *)(a1 + 300) )
      {
        v91 = *(unsigned int *)(a1 + 44);
        v92 = v147 - (v141 + v91);
        if ( (unsigned int)(v92 + 1) < 8 )
          v93 = v92 + 1;
        else
          v93 = 8;
        if ( v147 >= v141 + v91 )
          v94 = v93;
        else
          v94 = 0;
        v95 = (unsigned int)(v94 + v91);
        if ( (unsigned int)v91 < (unsigned int)v95 )
        {
          v96 = *(_QWORD *)(a1 + 112);
          v97 = *(_QWORD *)(a1 + 56);
          v98 = *(_DWORD *)(a1 + 52);
          v99 = *(_QWORD *)(a1 + 96);
          v100 = 56 - v98;
          v101 = 24 - v98;
          do
          {
            if ( v14 == 5 )
            {
              v102 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v141 + v91);
            }
            else
            {
              if ( v14 != 6 )
              {
                LODWORD(v103) = ((-1640531535 * *(_DWORD *)(v141 + v91)) ^ (unsigned int)v99) >> v101;
                goto LABEL_167;
              }
              v102 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v141 + v91);
            }
            v103 = (v102 ^ v99) >> v100;
LABEL_167:
            v104 = (unsigned int)v103 >> 8 << v16;
            _X17 = v96 + 4LL * (unsigned int)v104;
            __asm { PRFM            #0, [X17] }
            if ( v84 > 4 )
            {
              __asm { PRFM            #0, [X17,#0x40] }
              _X16 = v97 + v104;
              __asm { PRFM            #0, [X16] }
              if ( v84 != 5 )
                __asm { PRFM            #0, [X16,#0x20] }
            }
            else
            {
              _X16 = v97 + v104;
              __asm { PRFM            #0, [X16] }
            }
            *(_DWORD *)(v82 + 4 * (v91++ & 7)) = v103;
          }
          while ( v95 != v91 );
        }
        *(_DWORD *)(a1 + 300) = 0;
      }
      v5 = (_OWORD *)(v60 + v56);
      if ( v60 + v56 <= v147 )
      {
        v114 = v17;
        v115 = v138;
        v10 = v139;
        while ( 1 )
        {
          v17 = v115;
          v115 = v114;
          v116 = (_DWORD)v5 - v141;
          v117 = (_DWORD)v5 - v141 - v145;
          if ( (int)v5 - (int)v141 - *(_DWORD *)(a1 + 28) <= v145 || *(_DWORD *)(a1 + 40) != 0 )
            v117 = *(_DWORD *)(a1 + 28);
          v119 = (unsigned int)(v116 - v17);
          v120 = (unsigned int)v119 >= (unsigned int)v148 ? v141 : v139;
          if ( (unsigned int)v17 > v116 - v117 || (unsigned int)(v119 - v148) > 0xFFFFFFFC )
            break;
          v122 = (_DWORD *)(v120 + v119);
          if ( *(_DWORD *)v5 != *v122 )
            break;
          if ( (unsigned int)v119 >= (unsigned int)v148 )
            v123 = v7;
          else
            v123 = v142;
          v124 = sub_1004ECFC8((char *)v5 + 4, v122 + 1, v7, v123, v144);
          v125 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v5 <= v140 )
            *v125 = *v5;
          else
            sub_1004DD840(v125, v5, v5);
          v126 = *(_QWORD *)(a2 + 8);
          *(_WORD *)(v126 + 4) = 0;
          *(_DWORD *)v126 = 1;
          v16 = v146;
          if ( (unsigned __int64)(v124 + 1) >= 0x10000 )
          {
            v127 = (unsigned __int64)(v126 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 2;
            *(_DWORD *)(a2 + 76) = v127;
          }
          *(_WORD *)(v126 + 6) = v124 + 1;
          v5 = (_OWORD *)((char *)v5 + v124 + 4);
          *(_QWORD *)(a2 + 8) = v126 + 8;
          v114 = v17;
          v113 = v115;
          v18 = v5;
          if ( (unsigned __int64)v5 > v147 )
            goto LABEL_176;
        }
        v113 = v17;
        v17 = v114;
        v18 = v5;
        goto LABEL_176;
      }
      v18 = (_OWORD *)(v60 + v56);
      v10 = v139;
LABEL_175:
      v113 = v138;
LABEL_176:
      v138 = v113;
    }
    while ( (unsigned __int64)v18 < v147 );
  }
  *a3 = v17;
  a3[1] = v138;
  return v7 - (char *)v5;
}
