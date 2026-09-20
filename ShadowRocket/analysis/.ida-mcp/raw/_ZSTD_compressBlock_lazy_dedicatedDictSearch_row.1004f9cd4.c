// _ZSTD_compressBlock_lazy_dedicatedDictSearch_row @ 0x1004f9cd4
__int64 __fastcall ZSTD_compressBlock_lazy_dedicatedDictSearch_row(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        _OWORD *a4,
        __int64 a5)
{
  _OWORD *v5; // x25
  __int64 v6; // x27
  char *v7; // x28
  unsigned __int64 v8; // x3
  char *v9; // x23
  unsigned int v10; // w8
  int v11; // w22
  unsigned int v12; // w5
  unsigned int v13; // w8
  int v14; // w6
  __int64 v15; // x19
  char **v16; // x8
  char *v17; // x26
  __int64 v18; // x8
  int v19; // w10
  int v20; // w10
  int v21; // w9
  __int64 v22; // x9
  __int64 v23; // x10
  __int64 v24; // x11
  int v25; // w14
  __int64 v26; // x12
  char v27; // w13
  char v28; // w14
  __int64 v29; // x16
  unsigned int v30; // w17
  unsigned __int64 v31; // x16
  __int64 v32; // x17
  __int64 v45; // x8
  char *v46; // x9
  char *v47; // x3
  __int64 v48; // x0
  unsigned __int64 v49; // x20
  unsigned __int64 v50; // x0
  unsigned __int64 v51; // x24
  unsigned __int64 v52; // x8
  unsigned __int64 v53; // x24
  bool v54; // cc
  unsigned __int64 v55; // x20
  unsigned __int64 v56; // x27
  __int64 v57; // x21
  char *v58; // x28
  __int64 v59; // x8
  char *v60; // x9
  char *v61; // x3
  unsigned __int64 v62; // x0
  unsigned __int64 v63; // x0
  unsigned int v64; // w8
  unsigned int v65; // w9
  unsigned __int64 v66; // x8
  char *v67; // x10
  char *v68; // x9
  unsigned __int8 *v69; // x10
  unsigned __int8 *v70; // x11
  __int64 v71; // x21
  _OWORD *v72; // x0
  __int64 v73; // x8
  __int64 v74; // x4
  unsigned __int64 v75; // x9
  __int64 v76; // x9
  unsigned __int64 v77; // x8
  _OWORD *v78; // x9
  __int128 *v79; // x10
  __int128 v80; // t1
  __int64 v81; // x8
  int v82; // w10
  int v83; // w10
  int v84; // w9
  __int64 v85; // x9
  __int64 v86; // x10
  __int64 v87; // x11
  int v88; // w14
  __int64 v89; // x12
  char v90; // w13
  char v91; // w14
  unsigned __int64 v92; // x15
  unsigned __int64 v93; // x15
  __int64 v94; // x16
  unsigned int v103; // w8
  __int64 v104; // x0
  __int64 v105; // x20
  __int64 v106; // x8
  char *v107; // x9
  char *v108; // x9
  char *v109; // x3
  __int64 v110; // x26
  _OWORD *v111; // x0
  __int64 v112; // x8
  unsigned __int64 v113; // x10
  unsigned __int64 v114; // x10
  __int64 v117; // [xsp+20h] [xbp-100h]
  unsigned __int64 v118; // [xsp+28h] [xbp-F8h]
  __int64 v119; // [xsp+30h] [xbp-F0h]
  unsigned int v120; // [xsp+38h] [xbp-E8h]
  unsigned int v121; // [xsp+3Ch] [xbp-E4h]
  unsigned __int64 v123; // [xsp+48h] [xbp-D8h]
  unsigned __int64 v124; // [xsp+78h] [xbp-A8h]
  unsigned int v125; // [xsp+84h] [xbp-9Ch]
  char *v126; // [xsp+88h] [xbp-98h]
  char *v127; // [xsp+90h] [xbp-90h]
  char *v128; // [xsp+98h] [xbp-88h]
  char *v129; // [xsp+A0h] [xbp-80h]
  __int64 v130; // [xsp+A8h] [xbp-78h]
  int v131; // [xsp+B4h] [xbp-6Ch]
  __int64 v132; // [xsp+B8h] [xbp-68h]
  _QWORD v133[2]; // [xsp+C0h] [xbp-60h] BYREF

  v5 = a4;
  v6 = a1;
  v7 = (char *)a4 + a5;
  v8 = (unsigned __int64)a4 + a5 - 16;
  v9 = *(char **)(a1 + 8);
  v132 = *(unsigned int *)(a1 + 24);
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
    v14 = 4;
  else
    v14 = v13;
  v15 = *a3;
  v125 = a3[1];
  v16 = *(char ***)(a1 + 248);
  v128 = (__int64)&v9[v132];
  v129 = v16[1];
  v118 = (unsigned __int64)&v129[*((unsigned int *)v16 + 6)];
  v126 = *v16;
  if ( (_DWORD)v5 - ((_DWORD)v9 + (_DWORD)v132) - (_DWORD)v118 + (unsigned int)*v16 )
    v17 = (char *)v5;
  else
    v17 = (char *)v5 + 1;
  *(_DWORD *)(a1 + 300) = 0;
  v18 = *(unsigned int *)(a1 + 44);
  v19 = v8 - ((_DWORD)v9 + v18);
  if ( (unsigned int)(v19 + 1) < 8 )
    v20 = v19 + 1;
  else
    v20 = 8;
  if ( v8 >= (unsigned __int64)&v9[v18] )
    v21 = v20;
  else
    v21 = 0;
  v22 = (unsigned int)(v21 + v18);
  if ( (unsigned int)v18 < (unsigned int)v22 )
  {
    v23 = *(_QWORD *)(a1 + 112);
    v24 = *(_QWORD *)(a1 + 56);
    v25 = *(_DWORD *)(a1 + 52);
    v26 = *(_QWORD *)(a1 + 96);
    v27 = 56 - v25;
    v28 = 24 - v25;
    do
    {
      if ( v11 == 5 )
      {
        v29 = *(_QWORD *)&v9[v18];
        v30 = -1157627904;
      }
      else
      {
        if ( v11 != 6 )
        {
          LODWORD(v31) = ((-1640531535 * *(_DWORD *)&v9[v18]) ^ (unsigned int)v26) >> v28;
          goto LABEL_29;
        }
        v29 = *(_QWORD *)&v9[v18];
        v30 = -1080360960;
      }
      v31 = ((v29 * (v30 | 0xCF1BBCDC00000000LL)) ^ v26) >> v27;
LABEL_29:
      v32 = (unsigned int)v31 >> 8 << v14;
      _X0 = v23 + 4LL * (unsigned int)v32;
      __asm { PRFM            #0, [X0] }
      if ( v12 > 4 )
      {
        __asm { PRFM            #0, [X0,#0x40] }
        _X17 = v24 + v32;
        __asm { PRFM            #0, [X17] }
        if ( v12 != 5 )
          __asm { PRFM            #0, [X17,#0x20] }
      }
      else
      {
        _X17 = v24 + v32;
        __asm { PRFM            #0, [X17] }
      }
      *(_DWORD *)(v6 + 64 + 4 * (v18++ & 7)) = v31;
    }
    while ( v22 != v18 );
  }
  if ( (unsigned __int64)v17 < v8 )
  {
    v124 = (unsigned __int64)(v7 - 32);
    v119 = v6 + 64;
    v117 = (__int64)v5 + a5 - 16;
    v120 = v12;
    v121 = v132 + (_DWORD)v129 - (_DWORD)v126;
    v123 = v8;
    v131 = v14;
    v127 = v7;
    v130 = v6;
    do
    {
      v45 = (unsigned int)((_DWORD)v17 - (_DWORD)v9 - v15 + 1);
      v46 = &v129[(unsigned int)v45 - v121];
      if ( (unsigned int)v45 >= (unsigned int)v132 )
        v46 = &v9[v45];
      if ( (unsigned int)(v45 - v132) <= 0xFFFFFFFC && *(_DWORD *)v46 == *(_DWORD *)(v17 + 1) )
      {
        if ( (unsigned int)v45 >= (unsigned int)v132 )
          v47 = v7;
        else
          v47 = v126;
        v48 = sub_1004ECFC8(v17 + 5, v46 + 4, v7, v47, (char *)v128);
        v14 = v131;
        v49 = v48 + 4;
      }
      else
      {
        v49 = 0;
      }
      v133[0] = 999999999;
      if ( v11 == 6 )
      {
        if ( v14 == 6 )
        {
          v50 = sub_100513774(v6, v17, v7, v133);
        }
        else if ( v14 == 5 )
        {
          v50 = sub_100513004(v6, v17, v7, v133);
        }
        else
        {
          v50 = sub_1005128AC(v6, v17, v7, v133);
        }
      }
      else if ( v11 == 5 )
      {
        if ( v14 == 6 )
        {
          v50 = sub_100512130(v6, v17, v7, v133);
        }
        else if ( v14 == 5 )
        {
          v50 = sub_1005119C0(v6, v17, v7, v133);
        }
        else
        {
          v50 = sub_100511268(v6, v17, v7, v133);
        }
      }
      else if ( v14 == 6 )
      {
        v50 = sub_100510AF0(v6, v17, v7, v133);
      }
      else if ( v14 == 5 )
      {
        v50 = sub_100510384(v6, v17, v7, v133);
      }
      else
      {
        v50 = sub_10050FC30(v6, v17, v7, v133);
      }
      if ( v50 <= v49 )
        v51 = v49;
      else
        v51 = v50;
      if ( v51 < 4 )
      {
        v52 = v17 - (char *)v5;
        v17 += ((unsigned __int64)(v17 - (char *)v5) >> 8) + 1;
        *(_DWORD *)(v6 + 300) = v52 > 0x7FF;
        v53 = v123;
        v14 = v131;
        goto LABEL_157;
      }
      v54 = v50 > v49;
      if ( v50 <= v49 )
        v55 = 1;
      else
        v55 = v133[0];
      if ( v54 )
        v56 = (unsigned __int64)v17;
      else
        v56 = (unsigned __int64)(v17 + 1);
      v14 = v131;
      if ( (unsigned __int64)v17 < v123 )
      {
        v57 = 0;
        while ( 1 )
        {
          v58 = &v17[v57 + 1];
          v59 = (unsigned int)((_DWORD)v17 - (_DWORD)v9 - v15 + v57 + 1);
          v60 = &v129[(unsigned int)((_DWORD)v126 - v132 - (_DWORD)v129 - (_DWORD)v9 + 1 + (_DWORD)v17 - v15 + v57)];
          if ( (unsigned int)v59 >= (unsigned int)v132 )
            v60 = &v9[v59];
          if ( (unsigned int)(1 - (v132 + (_DWORD)v9) + (_DWORD)v17 - v15 + v57) <= 0xFFFFFFFC
            && *(_DWORD *)v60 == *(_DWORD *)v58 )
          {
            if ( (unsigned int)v59 >= (unsigned int)v132 )
              v61 = v127;
            else
              v61 = v126;
            v62 = sub_1004ECFC8(&v17[v57 + 5], v60 + 4, v127, v61, (char *)v128);
            if ( v62 > 0xFFFFFFFFFFFFFFFBLL )
            {
              v14 = v131;
            }
            else
            {
              v14 = v131;
              if ( 3 * ((int)v62 + 4) > (int)(__clz(v55) + 3 * v51 - 30) )
              {
                v56 = (unsigned __int64)&v17[v57 + 1];
                v55 = 1;
                v51 = v62 + 4;
              }
            }
          }
          v133[0] = 999999999;
          if ( v11 == 6 )
          {
            if ( v14 == 6 )
              v63 = sub_100513774(v130, &v17[v57 + 1], v127, v133);
            else
              v63 = v14 == 5
                  ? sub_100513004(v130, &v17[v57 + 1], v127, v133)
                  : sub_1005128AC(v130, &v17[v57 + 1], v127, v133);
          }
          else if ( v11 == 5 )
          {
            if ( v14 == 6 )
              v63 = sub_100512130(v130, &v17[v57 + 1], v127, v133);
            else
              v63 = v14 == 5
                  ? sub_1005119C0(v130, &v17[v57 + 1], v127, v133)
                  : sub_100511268(v130, &v17[v57 + 1], v127, v133);
          }
          else if ( v14 == 6 )
          {
            v63 = sub_100510AF0(v130, &v17[v57 + 1], v127, v133);
          }
          else
          {
            v63 = v14 == 5
                ? sub_100510384(v130, &v17[v57 + 1], v127, v133)
                : sub_10050FC30(v130, &v17[v57 + 1], v127, v133);
          }
          v14 = v131;
          if ( v63 < 4 || (int)(__clz(v133[0]) + 4 * v63 - 31) <= (int)(__clz(v55) + 4 * v51 - 27) )
            break;
          ++v57;
          v51 = v63;
          v55 = v133[0];
          v56 = (unsigned __int64)v58;
          if ( v117 - (_QWORD)v17 == v57 )
          {
            v56 = (unsigned __int64)&v17[v57];
            v55 = v133[0];
            v51 = v63;
            break;
          }
        }
        v7 = v127;
      }
      v64 = v125;
      if ( v55 > 3 )
      {
        v65 = v56 - (v55 + (_DWORD)v9) + 3;
        v66 = (unsigned __int64)&v9[v132];
        if ( (unsigned int)v132 > v65 )
          v66 = v118;
        v67 = &v129[-v121];
        if ( (unsigned int)v132 <= (int)v56 - ((int)v55 + (int)v9) + 3 )
          v67 = v9;
        if ( v56 > (unsigned __int64)v5 && (unsigned __int64)&v67[v65] > v66 )
        {
          v68 = (unsigned __int8 *)&v67[v65 - 1];
          v69 = (unsigned __int8 *)(v56 - 1);
          while ( *v69 == *v68 )
          {
            ++v51;
            v70 = v69 - 1;
            if ( v69 > (unsigned __int8 *)v5 )
            {
              --v69;
              v54 = (unsigned __int64)v68-- > v66;
              if ( v54 )
                continue;
            }
            v56 = (unsigned __int64)(v70 + 1);
            goto LABEL_121;
          }
          v56 = (unsigned __int64)(v69 + 1);
        }
LABEL_121:
        v64 = v15;
        v15 = (unsigned int)(v55 - 3);
      }
      v71 = v56 - (_QWORD)v5;
      v72 = *(_OWORD **)(a2 + 24);
      v125 = v64;
      if ( v56 <= v124 )
      {
        *v72 = *v5;
        v76 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v71 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v76 + v71;
          v73 = *(_QWORD *)(a2 + 8);
          v74 = v119;
          goto LABEL_132;
        }
        *(_OWORD *)(v76 + 16) = v5[1];
        if ( v71 >= 33 )
        {
          v77 = v76 + v71;
          v78 = (_OWORD *)(v76 + 32);
          v79 = v5 + 3;
          do
          {
            *v78 = *(v79 - 1);
            v80 = *v79;
            v79 += 2;
            v78[1] = v80;
            v78 += 2;
          }
          while ( (unsigned __int64)v78 < v77 );
        }
      }
      else
      {
        sub_1004DD840(v72, v5, v56);
        v14 = v131;
      }
      *(_QWORD *)(a2 + 24) += v71;
      v73 = *(_QWORD *)(a2 + 8);
      v74 = v119;
      if ( (unsigned __int64)v71 >= 0x10000 )
      {
        v75 = (unsigned __int64)(v73 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v75;
      }
LABEL_132:
      *(_WORD *)(v73 + 4) = v71;
      *(_DWORD *)v73 = v55;
      if ( v51 - 3 >= 0x10000 )
      {
        v114 = (unsigned __int64)(v73 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v114;
      }
      *(_WORD *)(v73 + 6) = v51 - 3;
      *(_QWORD *)(a2 + 8) = v73 + 8;
      if ( *(_DWORD *)(v130 + 300) )
      {
        v81 = *(unsigned int *)(v130 + 44);
        v82 = v123 - ((_DWORD)v9 + v81);
        if ( (unsigned int)(v82 + 1) < 8 )
          v83 = v82 + 1;
        else
          v83 = 8;
        if ( v123 >= (unsigned __int64)&v9[v81] )
          v84 = v83;
        else
          v84 = 0;
        v85 = (unsigned int)(v84 + v81);
        if ( (unsigned int)v81 < (unsigned int)v85 )
        {
          v86 = *(_QWORD *)(v130 + 112);
          v87 = *(_QWORD *)(v130 + 56);
          v88 = *(_DWORD *)(v130 + 52);
          v89 = *(_QWORD *)(v130 + 96);
          v90 = 56 - v88;
          v91 = 24 - v88;
          do
          {
            if ( v11 == 5 )
            {
              v92 = 0xCF1BBCDCBB000000LL * *(_QWORD *)&v9[v81];
            }
            else
            {
              if ( v11 != 6 )
              {
                LODWORD(v93) = ((-1640531535 * *(_DWORD *)&v9[v81]) ^ (unsigned int)v89) >> v91;
                goto LABEL_149;
              }
              v92 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)&v9[v81];
            }
            v93 = (v92 ^ v89) >> v90;
LABEL_149:
            v94 = (unsigned int)v93 >> 8 << v14;
            _X17 = v86 + 4LL * (unsigned int)v94;
            __asm { PRFM            #0, [X17] }
            if ( v120 > 4 )
            {
              __asm { PRFM            #0, [X17,#0x40] }
              _X16 = v87 + v94;
              __asm { PRFM            #0, [X16] }
              if ( v120 != 5 )
                __asm { PRFM            #0, [X16,#0x20] }
            }
            else
            {
              _X16 = v87 + v94;
              __asm { PRFM            #0, [X16] }
            }
            *(_DWORD *)(v74 + 4 * (v81++ & 7)) = v93;
          }
          while ( v85 != v81 );
        }
        *(_DWORD *)(v130 + 300) = 0;
      }
      v5 = (_OWORD *)(v56 + v51);
      v53 = v123;
      if ( (unsigned __int64)v5 <= v123 )
      {
        v104 = v15;
        v105 = v125;
        v6 = v130;
        while ( 1 )
        {
          v15 = v105;
          v105 = v104;
          v106 = (unsigned int)((_DWORD)v5 - (_DWORD)v9 - v15);
          v107 = &v129[-v121];
          if ( (unsigned int)v106 >= (unsigned int)v132 )
            v107 = v9;
          if ( (unsigned int)(v106 - v132) > 0xFFFFFFFC )
            break;
          v108 = &v107[v106];
          if ( *v108 != *(_DWORD *)v5 )
            break;
          if ( (unsigned int)v106 >= (unsigned int)v132 )
            v109 = v7;
          else
            v109 = v126;
          v110 = sub_1004ECFC8((char *)v5 + 4, v108 + 1, v7, v109, (char *)v128);
          v111 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v5 <= v124 )
            *v111 = *v5;
          else
            sub_1004DD840(v111, v5, v5);
          v112 = *(_QWORD *)(a2 + 8);
          *(_WORD *)(v112 + 4) = 0;
          *(_DWORD *)v112 = 1;
          v14 = v131;
          if ( (unsigned __int64)(v110 + 1) >= 0x10000 )
          {
            v113 = (unsigned __int64)(v112 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 2;
            *(_DWORD *)(a2 + 76) = v113;
          }
          *(_WORD *)(v112 + 6) = v110 + 1;
          v5 = (_OWORD *)((char *)v5 + v110 + 4);
          *(_QWORD *)(a2 + 8) = v112 + 8;
          v104 = v15;
          v103 = v105;
          v17 = (char *)v5;
          if ( (unsigned __int64)v5 > v123 )
            goto LABEL_158;
        }
        v103 = v15;
        v15 = v104;
        v17 = (char *)v5;
        goto LABEL_158;
      }
      v17 = (char *)v5;
      v6 = v130;
LABEL_157:
      v103 = v125;
LABEL_158:
      v125 = v103;
    }
    while ( (unsigned __int64)v17 < v53 );
  }
  *a3 = v15;
  a3[1] = v125;
  return v7 - (char *)v5;
}
