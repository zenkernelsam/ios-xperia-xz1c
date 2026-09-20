// _ZSTD_compressBlock_greedy_extDict_row @ 0x1004ffb84
__int64 __fastcall ZSTD_compressBlock_greedy_extDict_row(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        _OWORD *a4,
        __int64 a5)
{
  unsigned __int8 *v5; // x25
  unsigned __int64 v8; // x14
  __int64 v9; // x23
  __int64 v10; // x9
  int v11; // w8
  unsigned int v12; // w10
  int v13; // w24
  unsigned int v14; // w20
  unsigned int v15; // w10
  __int64 v16; // x19
  __int64 v17; // x26
  unsigned __int8 *v18; // x27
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
  int v44; // w10
  int v45; // w11
  __int64 v47; // x8
  __int64 v48; // x9
  bool v49; // cc
  _DWORD *v50; // x9
  char *v51; // x3
  __int64 v52; // x0
  unsigned __int8 *v53; // x5
  unsigned __int64 v54; // x28
  int v55; // w13
  unsigned __int64 v56; // x0
  unsigned __int64 v57; // x8
  unsigned int v58; // w10
  __int64 v59; // x9
  unsigned __int64 v60; // x8
  __int64 v61; // x11
  unsigned __int8 *v62; // x10
  unsigned __int8 *v63; // x9
  unsigned __int8 *v64; // x11
  __int64 v65; // x27
  _OWORD *v66; // x0
  unsigned __int8 *v67; // x1
  int v68; // w25
  char v69; // w0
  __int64 v70; // x8
  __int64 v71; // x4
  __int64 v72; // x9
  unsigned __int64 v73; // x8
  _OWORD *v74; // x9
  __int128 *v75; // x10
  __int128 v76; // t1
  __int64 v77; // x8
  int v78; // w10
  int v79; // w10
  int v80; // w9
  __int64 v81; // x9
  __int64 v82; // x10
  __int64 v83; // x11
  int v84; // w14
  __int64 v85; // x12
  char v86; // w13
  char v87; // w14
  unsigned __int64 v88; // x15
  unsigned __int64 v89; // x15
  __int64 v90; // x16
  __int64 v99; // x0
  __int64 v100; // x28
  int v101; // w10
  int v102; // w11
  __int64 v104; // x8
  __int64 v105; // x9
  _DWORD *v107; // x9
  char *v108; // x3
  __int64 v109; // x26
  _OWORD *v110; // x0
  __int64 v111; // x8
  unsigned __int64 v112; // x10
  unsigned __int64 v113; // x10
  unsigned __int64 v114; // x9
  unsigned __int64 v117; // [xsp+8h] [xbp-B8h]
  unsigned __int8 *v118; // [xsp+18h] [xbp-A8h]
  unsigned int v119; // [xsp+24h] [xbp-9Ch]
  __int64 v120; // [xsp+30h] [xbp-90h]
  unsigned __int64 v121; // [xsp+38h] [xbp-88h]
  char *v122; // [xsp+40h] [xbp-80h]
  unsigned int v123; // [xsp+4Ch] [xbp-74h]
  __int64 v124; // [xsp+50h] [xbp-70h]
  unsigned __int64 v125; // [xsp+58h] [xbp-68h]
  __int64 v126; // [xsp+60h] [xbp-60h]
  unsigned __int64 v127; // [xsp+68h] [xbp-58h] BYREF

  v5 = (unsigned __int8 *)a4;
  v122 = (char *)a4 + a5;
  v8 = (unsigned __int64)a4 + a5 - 16;
  v9 = *(_QWORD *)(a1 + 8);
  v124 = *(_QWORD *)(a1 + 16);
  v10 = *(unsigned int *)(a1 + 28);
  v126 = *(unsigned int *)(a1 + 24);
  v11 = *(_DWORD *)(a1 + 256);
  v12 = *(_DWORD *)(a1 + 272);
  if ( v12 >= 6 )
    v12 = 6;
  if ( v12 <= 4 )
    v13 = 4;
  else
    v13 = v12;
  v14 = *(_DWORD *)(a1 + 268);
  if ( v14 >= 6 )
    v15 = 6;
  else
    v15 = *(_DWORD *)(a1 + 268);
  if ( v15 <= 4 )
    v15 = 4;
  v119 = v15;
  v16 = *a3;
  v17 = a3[1];
  *(_DWORD *)(a1 + 300) = 0;
  v120 = v9 + v126;
  if ( (_OWORD *)(v9 + v126) == a4 )
    v18 = (unsigned __int8 *)a4 + 1;
  else
    v18 = (unsigned __int8 *)a4;
  v19 = *(unsigned int *)(a1 + 44);
  v20 = v8 - (v9 + v19);
  if ( (unsigned int)(v20 + 1) < 8 )
    v21 = v20 + 1;
  else
    v21 = 8;
  v125 = (unsigned __int64)a4 + a5 - 16;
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
      if ( v13 == 5 )
      {
        v30 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v9 + v19);
      }
      else
      {
        if ( v13 != 6 )
        {
          LODWORD(v31) = ((-1640531535 * *(_DWORD *)(v9 + v19)) ^ (unsigned int)v27) >> v29;
          goto LABEL_28;
        }
        v30 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v9 + v19);
      }
      v31 = (v30 ^ v27) >> v28;
LABEL_28:
      v32 = (unsigned int)v31 >> 8 << v119;
      _X5 = v24 + 4LL * (unsigned int)v32;
      __asm { PRFM            #0, [X5] }
      if ( v14 > 4 )
      {
        __asm { PRFM            #0, [X5,#0x40] }
        _X4 = v25 + v32;
        __asm { PRFM            #0, [X4] }
        if ( v14 != 5 )
          __asm { PRFM            #0, [X4,#0x20] }
      }
      else
      {
        _X4 = v25 + v32;
        __asm { PRFM            #0, [X4] }
      }
      *(_DWORD *)(a1 + 64 + 4 * (v19++ & 7)) = v31;
    }
    while ( v23 != v19 );
  }
  if ( (unsigned __int64)v18 < v125 )
  {
    v117 = v124 + v10;
    v123 = 1 << v11;
    v121 = (unsigned __int64)(v122 - 32);
    while ( 1 )
    {
      v44 = (_DWORD)v18 - v9 + 1;
      v45 = v44 - v123;
      if ( v44 - *(_DWORD *)(a1 + 28) <= v123 || *(_DWORD *)(a1 + 40) != 0 )
        v45 = *(_DWORD *)(a1 + 28);
      v47 = (unsigned int)(v44 - v16);
      v48 = v124;
      if ( (unsigned int)v47 >= (unsigned int)v126 )
        v48 = v9;
      v49 = (unsigned int)v16 > v44 - v45 || (unsigned int)(v47 - v126) > 0xFFFFFFFC;
      if ( v49 || (v50 = (_DWORD *)(v48 + v47), *(_DWORD *)(v18 + 1) != *v50) )
      {
        v127 = 999999999;
        if ( v13 == 6 )
        {
          if ( v119 == 6 )
          {
            v56 = sub_10050A0D4(a1, v18, v122, &v127);
          }
          else if ( v119 == 5 )
          {
            v56 = sub_100509B00(a1, v18, v122, &v127);
          }
          else
          {
            v56 = sub_100509544(a1, v18, v122, &v127);
          }
        }
        else if ( v13 == 5 )
        {
          if ( v119 == 6 )
          {
            v56 = sub_100508F5C(a1, v18, v122, &v127);
          }
          else if ( v119 == 5 )
          {
            v56 = sub_100508988(a1, v18, v122, &v127);
          }
          else
          {
            v56 = sub_1005083CC(a1, v18, v122, &v127);
          }
        }
        else if ( v119 == 6 )
        {
          v56 = sub_100507DE8(a1, v18, v122, &v127);
        }
        else if ( v119 == 5 )
        {
          v56 = sub_100507818(a1, v18, v122, &v127);
        }
        else
        {
          v56 = sub_100507260(a1, v18, v122, &v127);
        }
        v54 = v56;
        v53 = v18 + 1;
        if ( v56 )
        {
          v53 = v18;
          v55 = v127;
        }
        else
        {
          v55 = 1;
        }
        if ( v56 <= 3 )
        {
          v57 = v18 - v5;
          v18 += ((unsigned __int64)(v18 - v5) >> 8) + 1;
          *(_DWORD *)(a1 + 300) = v57 > 0x8FF;
          goto LABEL_148;
        }
        if ( v127 >= 4 )
        {
          v58 = (_DWORD)v18 - (v127 + v9) + 3;
          if ( (unsigned int)v126 <= v58 )
            v59 = v9;
          else
            v59 = v124;
          v60 = v9 + v126;
          if ( (unsigned int)v126 > v58 )
            v60 = v117;
          if ( v18 > v5 && v59 + (unsigned __int64)v58 > v60 )
          {
            v61 = v58;
            v62 = v53 - 1;
            v63 = (unsigned __int8 *)(v59 + v61 - 1);
            while ( *v62 == *v63 )
            {
              ++v54;
              v64 = v62 - 1;
              if ( v62 > v5 )
              {
                --v62;
                v49 = (unsigned __int64)v63-- > v60;
                if ( v49 )
                  continue;
              }
              v53 = v64 + 1;
              goto LABEL_87;
            }
            v53 = v62 + 1;
          }
LABEL_87:
          v17 = v16;
          v16 = (unsigned int)(v55 - 3);
        }
      }
      else
      {
        v51 = (unsigned int)v47 >= (unsigned int)v126 ? v122 : (char *)(v124 + v126);
        v52 = sub_1004ECFC8(v18 + 5, v50 + 1, v122, v51, v120);
        v53 = v18 + 1;
        v54 = v52 + 4;
        v55 = 1;
      }
      v65 = v53 - v5;
      v66 = *(_OWORD **)(a2 + 24);
      if ( (unsigned __int64)v53 > v121 )
        break;
      *v66 = *(_OWORD *)v5;
      v72 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v65 > 0x10 )
      {
        v118 = v53;
        *(_OWORD *)(v72 + 16) = *((_OWORD *)v5 + 1);
        v69 = v119;
        if ( v65 >= 33 )
        {
          v73 = v72 + v65;
          v74 = (_OWORD *)(v72 + 32);
          v75 = (__int128 *)(v5 + 48);
          do
          {
            *v74 = *(v75 - 1);
            v76 = *v75;
            v75 += 2;
            v74[1] = v76;
            v74 += 2;
          }
          while ( (unsigned __int64)v74 < v73 );
        }
        goto LABEL_90;
      }
      *(_QWORD *)(a2 + 24) = v72 + v65;
      v70 = *(_QWORD *)(a2 + 8);
      v69 = v119;
      v71 = a1 + 64;
LABEL_99:
      *(_WORD *)(v70 + 4) = v65;
      *(_DWORD *)v70 = v55;
      if ( v54 - 3 >= 0x10000 )
      {
        v113 = (unsigned __int64)(v70 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v113;
      }
      *(_WORD *)(v70 + 6) = v54 - 3;
      *(_QWORD *)(a2 + 8) = v70 + 8;
      if ( *(_DWORD *)(a1 + 300) )
      {
        v77 = *(unsigned int *)(a1 + 44);
        v78 = v125 - (v9 + v77);
        if ( (unsigned int)(v78 + 1) < 8 )
          v79 = v78 + 1;
        else
          v79 = 8;
        if ( v125 >= v9 + v77 )
          v80 = v79;
        else
          v80 = 0;
        v81 = (unsigned int)(v80 + v77);
        if ( (unsigned int)v77 < (unsigned int)v81 )
        {
          v82 = *(_QWORD *)(a1 + 112);
          v83 = *(_QWORD *)(a1 + 56);
          v84 = *(_DWORD *)(a1 + 52);
          v85 = *(_QWORD *)(a1 + 96);
          v86 = 56 - v84;
          v87 = 24 - v84;
          do
          {
            if ( v13 == 5 )
            {
              v88 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v9 + v77);
            }
            else
            {
              if ( v13 != 6 )
              {
                LODWORD(v89) = ((-1640531535 * *(_DWORD *)(v9 + v77)) ^ (unsigned int)v85) >> v87;
                goto LABEL_116;
              }
              v88 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v9 + v77);
            }
            v89 = (v88 ^ v85) >> v86;
LABEL_116:
            v90 = (unsigned int)v89 >> 8 << v69;
            _X17 = v82 + 4LL * (unsigned int)v90;
            __asm { PRFM            #0, [X17] }
            if ( v14 > 4 )
            {
              __asm { PRFM            #0, [X17,#0x40] }
              _X16 = v83 + v90;
              __asm { PRFM            #0, [X16] }
              if ( v14 != 5 )
                __asm { PRFM            #0, [X16,#0x20] }
            }
            else
            {
              _X16 = v83 + v90;
              __asm { PRFM            #0, [X16] }
            }
            *(_DWORD *)(v71 + 4 * (v77++ & 7)) = v89;
          }
          while ( v81 != v77 );
        }
        *(_DWORD *)(a1 + 300) = 0;
      }
      v5 = &v53[v54];
      if ( (unsigned __int64)&v53[v54] <= v125 )
      {
        v99 = v16;
        v100 = v17;
        while ( 1 )
        {
          v16 = v100;
          v100 = v99;
          v101 = (_DWORD)v5 - v9;
          v102 = (_DWORD)v5 - v9 - v123;
          if ( (int)v5 - (int)v9 - *(_DWORD *)(a1 + 28) <= v123 || *(_DWORD *)(a1 + 40) != 0 )
            v102 = *(_DWORD *)(a1 + 28);
          v104 = (unsigned int)(v101 - v16);
          v105 = v124;
          if ( (unsigned int)v104 >= (unsigned int)v126 )
            v105 = v9;
          if ( (unsigned int)v16 > v101 - v102 || (unsigned int)(v104 - v126) > 0xFFFFFFFC )
            break;
          v107 = (_DWORD *)(v105 + v104);
          if ( *(_DWORD *)v5 != *v107 )
            break;
          if ( (unsigned int)v104 >= (unsigned int)v126 )
            v108 = v122;
          else
            v108 = (char *)(v124 + v126);
          v109 = sub_1004ECFC8(v5 + 4, v107 + 1, v122, v108, v120);
          v110 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v5 <= v121 )
            *v110 = *(_OWORD *)v5;
          else
            sub_1004DD840(v110, v5, v5);
          v111 = *(_QWORD *)(a2 + 8);
          *(_WORD *)(v111 + 4) = 0;
          *(_DWORD *)v111 = 1;
          if ( (unsigned __int64)(v109 + 1) >= 0x10000 )
          {
            v112 = (unsigned __int64)(v111 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 2;
            *(_DWORD *)(a2 + 76) = v112;
          }
          *(_WORD *)(v111 + 6) = v109 + 1;
          v5 += v109 + 4;
          *(_QWORD *)(a2 + 8) = v111 + 8;
          v99 = v16;
          v17 = v100;
          v18 = v5;
          if ( (unsigned __int64)v5 > v125 )
            goto LABEL_148;
        }
        v17 = v16;
        v16 = v99;
      }
      v18 = v5;
LABEL_148:
      if ( (unsigned __int64)v18 >= v125 )
        goto LABEL_149;
    }
    v67 = v5;
    v118 = v53;
    v68 = v55;
    sub_1004DD840(v66, v67, v53);
    v55 = v68;
    v69 = v119;
LABEL_90:
    *(_QWORD *)(a2 + 24) += v65;
    v70 = *(_QWORD *)(a2 + 8);
    v71 = a1 + 64;
    if ( (unsigned __int64)v65 >= 0x10000 )
    {
      v114 = (unsigned __int64)(v70 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v114;
    }
    v53 = v118;
    goto LABEL_99;
  }
LABEL_149:
  *a3 = v16;
  a3[1] = v17;
  return v122 - (char *)v5;
}
