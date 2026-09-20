// _ZSTD_compressBlock_greedy_dedicatedDictSearch_row @ 0x1004f692c
__int64 __fastcall ZSTD_compressBlock_greedy_dedicatedDictSearch_row(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        char *a4,
        __int64 a5)
{
  char *v5; // x25
  unsigned __int64 v7; // x12
  char *v8; // x23
  unsigned int v9; // w8
  int v10; // w24
  unsigned int v11; // w20
  unsigned int v12; // w8
  __int64 v13; // x19
  __int64 v14; // x22
  char **v15; // x8
  __int64 v16; // x9
  char *v17; // x27
  __int64 v18; // x8
  int v19; // w10
  int v20; // w10
  int v21; // w9
  __int64 v22; // x9
  __int64 v23; // x10
  __int64 v24; // x11
  int v25; // w17
  __int64 v26; // x15
  char v27; // w16
  char v28; // w17
  __int64 v29; // x0
  unsigned __int64 v30; // x1
  unsigned __int64 v31; // x1
  __int64 v32; // x2
  char *v45; // x26
  __int64 v46; // x8
  char *v47; // x9
  char *v48; // x3
  __int64 v49; // x28
  int v50; // w13
  unsigned __int64 v51; // x0
  unsigned __int64 v52; // x8
  unsigned int v53; // w9
  unsigned __int64 v54; // x8
  char *v55; // x10
  char *v56; // x9
  unsigned __int8 *v57; // x10
  unsigned __int8 *v58; // x11
  __int64 v60; // x27
  _OWORD *v61; // x0
  char *v62; // x1
  int v63; // w25
  __int64 v64; // x8
  __int64 v65; // x0
  char v66; // w1
  __int64 v67; // x5
  unsigned __int64 v68; // x9
  __int64 v69; // x9
  unsigned __int64 v70; // x8
  _OWORD *v71; // x9
  __int128 *v72; // x10
  __int128 v73; // t1
  __int64 v74; // x8
  int v75; // w10
  int v76; // w10
  int v77; // w9
  __int64 v78; // x9
  __int64 v79; // x10
  __int64 v80; // x11
  int v81; // w14
  __int64 v82; // x12
  char v83; // w13
  char v84; // w14
  unsigned __int64 v85; // x15
  unsigned __int64 v86; // x15
  __int64 v87; // x16
  __int64 v96; // x0
  __int64 v97; // x28
  __int64 v98; // x8
  char *v99; // x9
  char *v100; // x9
  char *v101; // x3
  __int64 v102; // x26
  _OWORD *v103; // x0
  __int64 v104; // x8
  unsigned __int64 v105; // x10
  unsigned __int64 v106; // x10
  unsigned __int64 v109; // [xsp+10h] [xbp-C0h]
  unsigned int v110; // [xsp+24h] [xbp-ACh]
  char *v111; // [xsp+28h] [xbp-A8h]
  unsigned int v113; // [xsp+3Ch] [xbp-94h]
  char *v114; // [xsp+40h] [xbp-90h]
  char *v115; // [xsp+50h] [xbp-80h]
  unsigned __int64 v116; // [xsp+58h] [xbp-78h]
  char *v117; // [xsp+60h] [xbp-70h]
  unsigned __int64 v118; // [xsp+68h] [xbp-68h]
  __int64 v119; // [xsp+70h] [xbp-60h]
  unsigned __int64 v120; // [xsp+78h] [xbp-58h] BYREF

  v5 = a4;
  v117 = &a4[a5];
  v7 = (unsigned __int64)&a4[a5 - 16];
  v8 = *(char **)(a1 + 8);
  v119 = *(unsigned int *)(a1 + 24);
  v9 = *(_DWORD *)(a1 + 272);
  if ( v9 >= 6 )
    v9 = 6;
  if ( v9 <= 4 )
    v10 = 4;
  else
    v10 = v9;
  v11 = *(_DWORD *)(a1 + 268);
  if ( v11 >= 6 )
    v12 = 6;
  else
    v12 = *(_DWORD *)(a1 + 268);
  if ( v12 <= 4 )
    v12 = 4;
  v113 = v12;
  v13 = *a3;
  v14 = a3[1];
  v15 = *(char ***)(a1 + 248);
  v16 = *((unsigned int *)v15 + 6);
  v111 = v15[1];
  v115 = &v8[v119];
  v109 = (unsigned __int64)&v111[v16];
  v114 = *v15;
  if ( (_DWORD)a4 - ((_DWORD)v8 + (_DWORD)v119) - ((_DWORD)v111 + (_DWORD)v16) + (unsigned int)*v15 )
    v17 = a4;
  else
    v17 = a4 + 1;
  *(_DWORD *)(a1 + 300) = 0;
  v18 = *(unsigned int *)(a1 + 44);
  v19 = v7 - ((_DWORD)v8 + v18);
  if ( (unsigned int)(v19 + 1) < 8 )
    v20 = v19 + 1;
  else
    v20 = 8;
  v118 = (unsigned __int64)&a4[a5 - 16];
  if ( v7 >= (unsigned __int64)&v8[v18] )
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
    v29 = a1 + 64;
    do
    {
      if ( v10 == 5 )
      {
        v30 = 0xCF1BBCDCBB000000LL * *(_QWORD *)&v8[v18];
      }
      else
      {
        if ( v10 != 6 )
        {
          LODWORD(v31) = ((-1640531535 * *(_DWORD *)&v8[v18]) ^ (unsigned int)v26) >> v28;
          goto LABEL_28;
        }
        v30 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)&v8[v18];
      }
      v31 = (v30 ^ v26) >> v27;
LABEL_28:
      v32 = (unsigned int)v31 >> 8 << v113;
      _X3 = v23 + 4LL * (unsigned int)v32;
      __asm { PRFM            #0, [X3] }
      if ( v11 > 4 )
      {
        __asm { PRFM            #0, [X3,#0x40] }
        _X2 = v24 + v32;
        __asm { PRFM            #0, [X2] }
        if ( v11 != 5 )
          __asm { PRFM            #0, [X2,#0x20] }
      }
      else
      {
        _X2 = v24 + v32;
        __asm { PRFM            #0, [X2] }
      }
      *(_DWORD *)(v29 + 4 * (v18++ & 7)) = v31;
    }
    while ( v22 != v18 );
  }
  if ( (unsigned __int64)v17 < v118 )
  {
    v116 = (unsigned __int64)(v117 - 32);
    v110 = v119 + (_DWORD)v111 - (_DWORD)v114;
    while ( 1 )
    {
      v45 = v17 + 1;
      v46 = (unsigned int)((_DWORD)v17 - (_DWORD)v8 - v13 + 1);
      v47 = &v111[(unsigned int)v46 - v110];
      if ( (unsigned int)v46 >= (unsigned int)v119 )
        v47 = &v8[v46];
      if ( (unsigned int)(v46 - v119) <= 0xFFFFFFFC && *(_DWORD *)v47 == *(_DWORD *)v45 )
      {
        v48 = (unsigned int)v46 >= (unsigned int)v119 ? v117 : v114;
        v49 = sub_1004ECFC8(v17 + 5, v47 + 4, v117, v48, v115) + 4;
        v50 = 1;
      }
      else
      {
        v120 = 999999999;
        if ( v10 == 6 )
        {
          if ( v113 == 6 )
          {
            v51 = sub_100513774(a1, v17, v117, &v120);
          }
          else if ( v113 == 5 )
          {
            v51 = sub_100513004(a1, v17, v117, &v120);
          }
          else
          {
            v51 = sub_1005128AC(a1, v17, v117, &v120);
          }
        }
        else if ( v10 == 5 )
        {
          if ( v113 == 6 )
          {
            v51 = sub_100512130(a1, v17, v117, &v120);
          }
          else if ( v113 == 5 )
          {
            v51 = sub_1005119C0(a1, v17, v117, &v120);
          }
          else
          {
            v51 = sub_100511268(a1, v17, v117, &v120);
          }
        }
        else if ( v113 == 6 )
        {
          v51 = sub_100510AF0(a1, v17, v117, &v120);
        }
        else if ( v113 == 5 )
        {
          v51 = sub_100510384(a1, v17, v117, &v120);
        }
        else
        {
          v51 = sub_10050FC30(a1, v17, v117, &v120);
        }
        v49 = v51;
        if ( v51 )
        {
          v45 = v17;
          v50 = v120;
        }
        else
        {
          v50 = 1;
        }
        if ( v51 <= 3 )
        {
          v52 = v17 - v5;
          v17 += ((unsigned __int64)(v17 - v5) >> 8) + 1;
          *(_DWORD *)(a1 + 300) = v52 > 0x7FF;
          goto LABEL_130;
        }
        if ( v120 >= 4 )
        {
          v53 = (_DWORD)v17 - (_DWORD)v8 - v120 + 3;
          v54 = (unsigned __int64)&v8[v119];
          if ( (unsigned int)v119 > v53 )
            v54 = v109;
          v55 = &v111[-v110];
          if ( (unsigned int)v119 <= (int)v17 - (int)v8 - (int)v120 + 3 )
            v55 = v8;
          if ( v17 > v5 && (unsigned __int64)&v55[v53] > v54 )
          {
            v56 = &v55[v53 - 1];
            v57 = (unsigned __int8 *)(v45 - 1);
            while ( *v57 == (unsigned __int8)*v56 )
            {
              ++v49;
              v58 = v57 - 1;
              if ( v57 > (unsigned __int8 *)v5 )
              {
                --v57;
                if ( (unsigned __int64)v56-- > v54 )
                  continue;
              }
              v45 = (char *)(v58 + 1);
              goto LABEL_78;
            }
            v45 = (char *)(v57 + 1);
          }
LABEL_78:
          v14 = v13;
          v13 = (unsigned int)(v50 - 3);
        }
      }
      v60 = v45 - v5;
      v61 = *(_OWORD **)(a2 + 24);
      if ( (unsigned __int64)v45 > v116 )
        break;
      *v61 = *(_OWORD *)v5;
      v69 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v60 > 0x10 )
      {
        *(_OWORD *)(v69 + 16) = *((_OWORD *)v5 + 1);
        if ( v60 >= 33 )
        {
          v70 = v69 + v60;
          v71 = (_OWORD *)(v69 + 32);
          v72 = (__int128 *)(v5 + 48);
          do
          {
            *v71 = *(v72 - 1);
            v73 = *v72;
            v72 += 2;
            v71[1] = v73;
            v71 += 2;
          }
          while ( (unsigned __int64)v71 < v70 );
        }
        goto LABEL_81;
      }
      *(_QWORD *)(a2 + 24) = v69 + v60;
      v64 = *(_QWORD *)(a2 + 8);
      v65 = a1;
      v66 = v113;
      v67 = a1 + 64;
LABEL_89:
      *(_WORD *)(v64 + 4) = v60;
      *(_DWORD *)v64 = v50;
      if ( (unsigned __int64)(v49 - 3) >= 0x10000 )
      {
        v106 = (unsigned __int64)(v64 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v106;
      }
      *(_WORD *)(v64 + 6) = v49 - 3;
      *(_QWORD *)(a2 + 8) = v64 + 8;
      if ( *(_DWORD *)(v65 + 300) )
      {
        v74 = *(unsigned int *)(v65 + 44);
        v75 = v118 - ((_DWORD)v8 + v74);
        if ( (unsigned int)(v75 + 1) < 8 )
          v76 = v75 + 1;
        else
          v76 = 8;
        if ( v118 >= (unsigned __int64)&v8[v74] )
          v77 = v76;
        else
          v77 = 0;
        v78 = (unsigned int)(v77 + v74);
        if ( (unsigned int)v74 < (unsigned int)v78 )
        {
          v79 = *(_QWORD *)(v65 + 112);
          v80 = *(_QWORD *)(v65 + 56);
          v81 = *(_DWORD *)(v65 + 52);
          v82 = *(_QWORD *)(v65 + 96);
          v83 = 56 - v81;
          v84 = 24 - v81;
          do
          {
            if ( v10 == 5 )
            {
              v85 = 0xCF1BBCDCBB000000LL * *(_QWORD *)&v8[v74];
            }
            else
            {
              if ( v10 != 6 )
              {
                LODWORD(v86) = ((-1640531535 * *(_DWORD *)&v8[v74]) ^ (unsigned int)v82) >> v84;
                goto LABEL_106;
              }
              v85 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)&v8[v74];
            }
            v86 = (v85 ^ v82) >> v83;
LABEL_106:
            v87 = (unsigned int)v86 >> 8 << v66;
            _X17 = v79 + 4LL * (unsigned int)v87;
            __asm { PRFM            #0, [X17] }
            if ( v11 > 4 )
            {
              __asm { PRFM            #0, [X17,#0x40] }
              _X16 = v80 + v87;
              __asm { PRFM            #0, [X16] }
              if ( v11 != 5 )
                __asm { PRFM            #0, [X16,#0x20] }
            }
            else
            {
              _X16 = v80 + v87;
              __asm { PRFM            #0, [X16] }
            }
            *(_DWORD *)(v67 + 4 * (v74++ & 7)) = v86;
          }
          while ( v78 != v74 );
        }
        *(_DWORD *)(v65 + 300) = 0;
      }
      v5 = &v45[v49];
      if ( (unsigned __int64)&v45[v49] <= v118 )
      {
        v96 = v13;
        v97 = v14;
        while ( 1 )
        {
          v13 = v97;
          v97 = v96;
          v98 = (unsigned int)((_DWORD)v5 - (_DWORD)v8 - v13);
          v99 = &v111[-v110];
          if ( (unsigned int)v98 >= (unsigned int)v119 )
            v99 = v8;
          if ( (unsigned int)(v98 - v119) > 0xFFFFFFFC )
            break;
          v100 = &v99[v98];
          if ( *(_DWORD *)v100 != *(_DWORD *)v5 )
            break;
          if ( (unsigned int)v98 >= (unsigned int)v119 )
            v101 = v117;
          else
            v101 = v114;
          v102 = sub_1004ECFC8(v5 + 4, v100 + 4, v117, v101, v115);
          v103 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v5 <= v116 )
            *v103 = *(_OWORD *)v5;
          else
            sub_1004DD840(v103, v5, v5);
          v104 = *(_QWORD *)(a2 + 8);
          *(_WORD *)(v104 + 4) = 0;
          *(_DWORD *)v104 = 1;
          if ( (unsigned __int64)(v102 + 1) >= 0x10000 )
          {
            v105 = (unsigned __int64)(v104 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 2;
            *(_DWORD *)(a2 + 76) = v105;
          }
          *(_WORD *)(v104 + 6) = v102 + 1;
          v5 += v102 + 4;
          *(_QWORD *)(a2 + 8) = v104 + 8;
          v96 = v13;
          v14 = v97;
          v17 = v5;
          if ( (unsigned __int64)v5 > v118 )
            goto LABEL_130;
        }
        v14 = v13;
        v13 = v96;
      }
      v17 = v5;
LABEL_130:
      if ( (unsigned __int64)v17 >= v118 )
        goto LABEL_131;
    }
    v62 = v5;
    v63 = v50;
    sub_1004DD840(v61, v62, v45);
    v50 = v63;
LABEL_81:
    *(_QWORD *)(a2 + 24) += v60;
    v64 = *(_QWORD *)(a2 + 8);
    v65 = a1;
    v66 = v113;
    v67 = a1 + 64;
    if ( (unsigned __int64)v60 >= 0x10000 )
    {
      v68 = (unsigned __int64)(v64 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v68;
    }
    goto LABEL_89;
  }
LABEL_131:
  *a3 = v13;
  a3[1] = v14;
  return v117 - v5;
}
