// _ZSTD_compressBlock_greedy_row @ 0x1004f57f0
unsigned __int64 __fastcall ZSTD_compressBlock_greedy_row(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        _OWORD *a4,
        __int64 a5)
{
  _OWORD *v5; // x23
  unsigned __int64 v7; // x24
  unsigned __int64 v8; // x4
  __int64 v9; // x13
  __int64 v10; // x9
  unsigned int v11; // w8
  int v12; // w28
  unsigned int v13; // w22
  unsigned int v14; // w8
  unsigned int v15; // w1
  unsigned int v16; // w5
  _OWORD *v17; // x25
  int v18; // w10
  unsigned int v19; // w8
  int v20; // w12
  __int64 v21; // x8
  unsigned int v23; // w6
  __int64 v24; // x20
  __int64 v25; // x27
  int v26; // w10
  int v27; // w10
  int v28; // w9
  __int64 v29; // x9
  __int64 v30; // x10
  __int64 v31; // x11
  int v32; // w14
  __int64 v33; // x12
  char v34; // w13
  char v35; // w14
  __int64 v36; // x15
  __int64 v37; // x16
  unsigned int v38; // w17
  unsigned __int64 v39; // x16
  __int64 v40; // x17
  unsigned __int64 v52; // x19
  unsigned __int64 v53; // x3
  char *v54; // x9
  __int64 *v55; // x11
  __int64 v56; // x12
  unsigned __int16 *v57; // x10
  __int64 v58; // x13
  __int64 v59; // t1
  __int64 v60; // x14
  __int64 v61; // t1
  unsigned __int64 v62; // x9
  unsigned __int64 v63; // x0
  unsigned __int64 v64; // x26
  int v65; // w13
  __int64 v66; // x24
  _OWORD *v67; // x0
  _OWORD *v68; // x1
  int v69; // w23
  __int64 v70; // x8
  __int64 v71; // x0
  __int64 v72; // x5
  char v73; // w6
  __int64 v74; // x23
  __int64 v75; // x9
  unsigned __int64 v76; // x8
  _OWORD *v77; // x9
  __int128 *v78; // x10
  __int128 v79; // t1
  __int64 v80; // x8
  int v81; // w10
  int v82; // w10
  int v83; // w9
  __int64 v84; // x9
  __int64 v85; // x10
  __int64 v86; // x11
  int v87; // w14
  __int64 v88; // x12
  char v89; // w13
  char v90; // w14
  unsigned __int64 v91; // x15
  unsigned __int64 v92; // x15
  __int64 v93; // x16
  __int64 v102; // x8
  __int64 v103; // x26
  char *v104; // x8
  __int64 *v105; // x10
  __int64 v106; // x11
  unsigned __int16 *v107; // x9
  __int64 v108; // x12
  __int64 v109; // t1
  __int64 v110; // x13
  __int64 v111; // t1
  unsigned __int64 v112; // x20
  _OWORD *v113; // x0
  __int64 v114; // x8
  unsigned __int64 v115; // x10
  unsigned __int64 v116; // x8
  unsigned __int64 v117; // x9
  unsigned __int64 v118; // x8
  int v119; // t1
  unsigned __int64 v120; // x10
  unsigned __int64 v121; // x9
  unsigned __int64 v122; // x10
  unsigned int v123; // w8
  unsigned int v124; // w9
  bool v125; // cc
  unsigned int v127; // [xsp+Ch] [xbp-C4h]
  unsigned int v128; // [xsp+10h] [xbp-C0h]
  unsigned int v129; // [xsp+14h] [xbp-BCh]
  unsigned int *v130; // [xsp+18h] [xbp-B8h]
  unsigned __int64 v131; // [xsp+20h] [xbp-B0h]
  unsigned __int64 v132; // [xsp+38h] [xbp-98h]
  __int64 v134; // [xsp+48h] [xbp-88h]
  unsigned int v135; // [xsp+54h] [xbp-7Ch]
  unsigned __int64 v136; // [xsp+58h] [xbp-78h]
  unsigned __int64 v137; // [xsp+60h] [xbp-70h]
  unsigned __int64 v138; // [xsp+68h] [xbp-68h]
  unsigned __int64 v139; // [xsp+70h] [xbp-60h]
  unsigned __int64 v140; // [xsp+78h] [xbp-58h] BYREF

  v5 = a4;
  v7 = (unsigned __int64)a4 + a5;
  v8 = (unsigned __int64)a4 + a5 - 16;
  v9 = *(_QWORD *)(a1 + 8);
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
  v135 = v14;
  v15 = *a3;
  v16 = a3[1];
  v131 = v9 + v10;
  if ( (_DWORD)a4 == (_DWORD)v9 + (_DWORD)v10 )
    v17 = (_OWORD *)((char *)a4 + 1);
  else
    v17 = a4;
  v18 = (_DWORD)v17 - v9;
  v19 = 1 << *(_DWORD *)(a1 + 256);
  v20 = (_DWORD)v17 - v9 - v19;
  v125 = (int)v17 - (int)v9 - (int)v10 > v19;
  v21 = *(unsigned int *)(a1 + 44);
  if ( v125 && *(_DWORD *)(a1 + 40) == 0 )
    LODWORD(v10) = v20;
  v23 = v18 - v10;
  if ( v16 <= v18 - (int)v10 )
    v24 = v16;
  else
    v24 = 0;
  if ( v15 <= v23 )
    v25 = v15;
  else
    v25 = 0;
  v134 = *(_QWORD *)(a1 + 8);
  *(_DWORD *)(a1 + 300) = 0;
  v26 = v8 - (v9 + v21);
  if ( (unsigned int)(v26 + 1) < 8 )
    v27 = v26 + 1;
  else
    v27 = 8;
  if ( v8 >= v9 + v21 )
    v28 = v27;
  else
    v28 = 0;
  v29 = (unsigned int)(v28 + v21);
  if ( (unsigned int)v21 < (unsigned int)v29 )
  {
    v30 = *(_QWORD *)(a1 + 112);
    v31 = *(_QWORD *)(a1 + 56);
    v32 = *(_DWORD *)(a1 + 52);
    v33 = *(_QWORD *)(a1 + 96);
    v34 = 56 - v32;
    v35 = 24 - v32;
    v36 = a1 + 64;
    do
    {
      if ( v12 == 5 )
      {
        v37 = *(_QWORD *)(v134 + v21);
        v38 = -1157627904;
      }
      else
      {
        if ( v12 != 6 )
        {
          LODWORD(v39) = ((-1640531535 * *(_DWORD *)(v134 + v21)) ^ (unsigned int)v33) >> v35;
          goto LABEL_39;
        }
        v37 = *(_QWORD *)(v134 + v21);
        v38 = -1080360960;
      }
      v39 = ((v37 * (v38 | 0xCF1BBCDC00000000LL)) ^ v33) >> v34;
LABEL_39:
      v40 = (unsigned int)v39 >> 8 << v135;
      _X0 = v30 + 4LL * (unsigned int)v40;
      __asm { PRFM            #0, [X0] }
      if ( v13 > 4 )
      {
        __asm { PRFM            #0, [X0,#0x40] }
        _X17 = v31 + v40;
        __asm { PRFM            #0, [X17] }
        if ( v13 != 5 )
          __asm { PRFM            #0, [X17,#0x20] }
      }
      else
      {
        _X17 = v31 + v40;
        __asm { PRFM            #0, [X17] }
      }
      *(_DWORD *)(v36 + 4 * (v21++ & 7)) = v39;
    }
    while ( v29 != v21 );
  }
  if ( (unsigned __int64)v17 < v8 )
  {
    v127 = v23;
    v128 = v16;
    v129 = v15;
    v130 = a3;
    v52 = v7 - 7;
    v139 = v7 - 3;
    v53 = v7 - 32;
    v132 = v7;
    v136 = v8;
    v137 = v7 - 32;
    v138 = v7 - 1;
    while ( !(_DWORD)v25 || *(_DWORD *)((char *)v17 - (unsigned int)v25 + 1) != *(_DWORD *)((char *)v17 + 1) )
    {
      v140 = 999999999;
      if ( v12 == 6 )
      {
        if ( v135 == 6 )
        {
          v63 = sub_1005062BC(a1, v17, v7, &v140);
        }
        else if ( v135 == 5 )
        {
          v63 = sub_100505D6C(a1, v17, v7, &v140);
        }
        else
        {
          v63 = sub_100505834(a1, v17, v7, &v140);
        }
      }
      else if ( v12 == 5 )
      {
        if ( v135 == 6 )
        {
          v63 = sub_1005052D8(a1, v17, v7, &v140);
        }
        else if ( v135 == 5 )
        {
          v63 = sub_100504D88(a1, v17, v7, &v140);
        }
        else
        {
          v63 = sub_100504850(a1, v17, v7, &v140);
        }
      }
      else if ( v135 == 6 )
      {
        v63 = sub_1005042F8(a1, v17, v7, &v140);
      }
      else if ( v135 == 5 )
      {
        v63 = sub_100503DAC(a1, v17, v7, &v140);
      }
      else
      {
        v63 = sub_100503878(a1, v17, v7, &v140);
      }
      v64 = v63;
      if ( v63 )
        v65 = v140;
      else
        v65 = 1;
      v8 = v136;
      v53 = v137;
      if ( v63 > 3 )
      {
        if ( v140 >= 4 )
        {
          if ( v17 > v5 && (unsigned __int64)v17 - v140 + 3 > v131 )
          {
            v117 = 2 - v140;
            v118 = (unsigned __int64)v17;
            while ( 1 )
            {
              v119 = *(unsigned __int8 *)--v118;
              if ( v119 != *((unsigned __int8 *)v17 + v117) )
                break;
              ++v64;
              if ( v118 > (unsigned __int64)v5 )
              {
                v120 = (unsigned __int64)v17 + v117;
                v17 = (_OWORD *)v118;
                if ( v120 > v131 )
                  continue;
              }
              goto LABEL_167;
            }
          }
          v118 = (unsigned __int64)v17;
LABEL_167:
          v24 = v25;
          v25 = (unsigned int)(v65 - 3);
          v17 = (_OWORD *)v118;
        }
LABEL_78:
        v66 = (char *)v17 - (char *)v5;
        v67 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v17 > v53 )
        {
          v68 = v5;
          v69 = v65;
          sub_1004DD840(v67, v68, v17);
          v65 = v69;
          v8 = v136;
          goto LABEL_80;
        }
        *v67 = *v5;
        v75 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v66 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v75 + v66;
          v70 = *(_QWORD *)(a2 + 8);
          v71 = a1;
          v72 = v134;
          v73 = v135;
          v74 = a1 + 64;
        }
        else
        {
          *(_OWORD *)(v75 + 16) = v5[1];
          if ( v66 >= 33 )
          {
            v76 = v75 + v66;
            v77 = (_OWORD *)(v75 + 32);
            v78 = v5 + 3;
            do
            {
              *v77 = *(v78 - 1);
              v79 = *v78;
              v78 += 2;
              v77[1] = v79;
              v77 += 2;
            }
            while ( (unsigned __int64)v77 < v76 );
          }
LABEL_80:
          *(_QWORD *)(a2 + 24) += v66;
          v70 = *(_QWORD *)(a2 + 8);
          v71 = a1;
          v72 = v134;
          v73 = v135;
          v74 = a1 + 64;
          if ( (unsigned __int64)v66 >= 0x10000 )
          {
            v121 = (unsigned __int64)(v70 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 1;
            *(_DWORD *)(a2 + 76) = v121;
          }
          v53 = v137;
        }
        *(_WORD *)(v70 + 4) = v66;
        *(_DWORD *)v70 = v65;
        if ( v64 - 3 >= 0x10000 )
        {
          v122 = (unsigned __int64)(v70 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v122;
        }
        *(_WORD *)(v70 + 6) = v64 - 3;
        *(_QWORD *)(a2 + 8) = v70 + 8;
        v7 = v132;
        if ( *(_DWORD *)(v71 + 300) )
        {
          v80 = *(unsigned int *)(v71 + 44);
          v81 = v8 - (v72 + v80);
          if ( (unsigned int)(v81 + 1) < 8 )
            v82 = v81 + 1;
          else
            v82 = 8;
          if ( v8 >= v72 + v80 )
            v83 = v82;
          else
            v83 = 0;
          v84 = (unsigned int)(v83 + v80);
          if ( (unsigned int)v80 < (unsigned int)v84 )
          {
            v85 = *(_QWORD *)(v71 + 112);
            v86 = *(_QWORD *)(v71 + 56);
            v87 = *(_DWORD *)(v71 + 52);
            v88 = *(_QWORD *)(v71 + 96);
            v89 = 56 - v87;
            v90 = 24 - v87;
            do
            {
              if ( v12 == 5 )
              {
                v91 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v72 + v80);
              }
              else
              {
                if ( v12 != 6 )
                {
                  LODWORD(v92) = ((-1640531535 * *(_DWORD *)(v72 + v80)) ^ (unsigned int)v88) >> v90;
                  goto LABEL_106;
                }
                v91 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v72 + v80);
              }
              v92 = (v91 ^ v88) >> v89;
LABEL_106:
              v93 = (unsigned int)v92 >> 8 << v73;
              _X17 = v85 + 4LL * (unsigned int)v93;
              __asm { PRFM            #0, [X17] }
              if ( v13 > 4 )
              {
                __asm { PRFM            #0, [X17,#0x40] }
                _X16 = v86 + v93;
                __asm { PRFM            #0, [X16] }
                if ( v13 != 5 )
                  __asm { PRFM            #0, [X16,#0x20] }
              }
              else
              {
                _X16 = v86 + v93;
                __asm { PRFM            #0, [X16] }
              }
              *(_DWORD *)(v74 + 4 * (v80++ & 7)) = v92;
            }
            while ( v84 != v80 );
          }
          *(_DWORD *)(v71 + 300) = 0;
        }
        v5 = (_OWORD *)((char *)v17 + v64);
        if ( (_DWORD)v24 && (unsigned __int64)v5 <= v8 )
        {
          v102 = v25;
          v103 = v24;
          while ( 1 )
          {
            v25 = v103;
            v103 = v102;
            if ( *(_DWORD *)v5 != *(_DWORD *)((char *)v5 - (unsigned int)v25) )
            {
              v24 = v25;
              v25 = v102;
              break;
            }
            v104 = (char *)v5 + 4;
            v105 = (__int64 *)((char *)v5 - (unsigned int)v25 + 4);
            if ( v52 <= (unsigned __int64)v5 + 4 )
            {
              v107 = (unsigned __int16 *)v5 + 2;
            }
            else
            {
              if ( *v105 != *(_QWORD *)v104 )
              {
                v112 = __clz(__rbit64(*(_QWORD *)v104 ^ *v105)) >> 3;
                goto LABEL_134;
              }
              v106 = 0;
              v107 = (unsigned __int16 *)v5 + 6;
              v105 = (__int64 *)((char *)v5 - (unsigned int)v25 + 12);
              while ( (unsigned __int64)v107 < v52 )
              {
                v109 = *v105++;
                v108 = v109;
                v111 = *(_QWORD *)v107;
                v107 += 4;
                v110 = v111;
                v106 += 8;
                if ( v108 != v111 )
                {
                  v112 = v106 + (__clz(__rbit64(v110 ^ v108)) >> 3);
                  goto LABEL_134;
                }
              }
            }
            if ( (unsigned __int64)v107 < v139 && *(_DWORD *)v105 == *(_DWORD *)v107 )
            {
              v105 = (__int64 *)((char *)v105 + 4);
              v107 += 2;
            }
            if ( (unsigned __int64)v107 < v138 && *(unsigned __int16 *)v105 == *v107 )
            {
              v105 = (__int64 *)((char *)v105 + 2);
              ++v107;
            }
            if ( (unsigned __int64)v107 < v132 && *(unsigned __int8 *)v105 == *(unsigned __int8 *)v107 )
              v107 = (unsigned __int16 *)((char *)v107 + 1);
            v112 = (char *)v107 - v104;
LABEL_134:
            v113 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v53 )
            {
              *v113 = *v5;
            }
            else
            {
              sub_1004DD840(v113, v5, v5);
              v8 = v136;
              v53 = v137;
            }
            v114 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v114 + 4) = 0;
            *(_DWORD *)v114 = 1;
            if ( v112 + 1 >= 0x10000 )
            {
              v115 = (unsigned __int64)(v114 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v115;
            }
            *(_WORD *)(v114 + 6) = v112 + 1;
            *(_QWORD *)(a2 + 8) = v114 + 8;
            v5 = (_OWORD *)((char *)v5 + v112 + 4);
            if ( !(_DWORD)v103 )
            {
              v24 = v103;
              break;
            }
            v102 = v25;
            v24 = v103;
            v17 = v5;
            if ( (unsigned __int64)v5 > v8 )
              goto LABEL_156;
          }
        }
        v17 = v5;
        goto LABEL_156;
      }
      v116 = (char *)v17 - (char *)v5;
      v17 = (_OWORD *)((char *)v17 + ((unsigned __int64)((char *)v17 - (char *)v5) >> 8) + 1);
      *(_DWORD *)(a1 + 300) = v116 > 0x7FF;
LABEL_156:
      if ( (unsigned __int64)v17 >= v8 )
      {
        a3 = v130;
        v16 = v128;
        v15 = v129;
        v23 = v127;
        goto LABEL_168;
      }
    }
    v54 = (char *)v17 + 5;
    v55 = (__int64 *)((char *)v17 - (unsigned int)v25 + 5);
    if ( v52 <= (unsigned __int64)v17 + 5 )
    {
      v57 = (unsigned __int16 *)((char *)v17 + 5);
    }
    else
    {
      if ( *v55 != *(_QWORD *)v54 )
      {
        v62 = __clz(__rbit64(*(_QWORD *)v54 ^ *v55)) >> 3;
LABEL_77:
        v64 = v62 + 4;
        v17 = (_OWORD *)((char *)v17 + 1);
        v65 = 1;
        goto LABEL_78;
      }
      v56 = 0;
      v57 = (unsigned __int16 *)((char *)v17 + 13);
      v55 = (__int64 *)((char *)v17 - (unsigned int)v25 + 13);
      while ( (unsigned __int64)v57 < v52 )
      {
        v59 = *v55++;
        v58 = v59;
        v61 = *(_QWORD *)v57;
        v57 += 4;
        v60 = v61;
        v56 += 8;
        if ( v58 != v61 )
        {
          v62 = v56 + (__clz(__rbit64(v60 ^ v58)) >> 3);
          goto LABEL_77;
        }
      }
    }
    if ( (unsigned __int64)v57 < v139 && *(_DWORD *)v55 == *(_DWORD *)v57 )
    {
      v55 = (__int64 *)((char *)v55 + 4);
      v57 += 2;
    }
    if ( (unsigned __int64)v57 < v138 && *(unsigned __int16 *)v55 == *v57 )
    {
      v55 = (__int64 *)((char *)v55 + 2);
      ++v57;
    }
    if ( (unsigned __int64)v57 < v7 && *(unsigned __int8 *)v55 == *(unsigned __int8 *)v57 )
      v57 = (unsigned __int16 *)((char *)v57 + 1);
    v62 = (char *)v57 - v54;
    goto LABEL_77;
  }
LABEL_168:
  if ( v15 <= v23 )
    v123 = 0;
  else
    v123 = v15;
  if ( v16 <= v23 )
    v124 = 0;
  else
    v124 = v16;
  if ( (_DWORD)v25 )
  {
    v123 = v25;
    v125 = v15 > v23;
  }
  else
  {
    v125 = 0;
  }
  if ( v125 )
    v124 = v15;
  if ( (_DWORD)v24 )
    v124 = v24;
  *a3 = v123;
  a3[1] = v124;
  return v7 - (_QWORD)v5;
}
