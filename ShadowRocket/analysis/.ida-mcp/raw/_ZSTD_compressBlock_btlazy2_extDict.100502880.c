// _ZSTD_compressBlock_btlazy2_extDict @ 0x100502880
__int64 __fastcall ZSTD_compressBlock_btlazy2_extDict(__int64 a1, __int64 a2, unsigned int *a3, char *a4, __int64 a5)
{
  char *v5; // x25
  char *v6; // x24
  __int64 v7; // x23
  __int64 v8; // x9
  __int64 v9; // x21
  int v10; // w8
  unsigned int v11; // w10
  __int64 v12; // x19
  unsigned int v13; // w26
  char *v14; // x27
  _DWORD *v15; // x28
  int v16; // w20
  int v17; // w10
  int v18; // w11
  __int64 v20; // x8
  __int64 v21; // x9
  bool v22; // cc
  _DWORD *v23; // x9
  char *v24; // x3
  unsigned __int64 v25; // x22
  unsigned __int64 v26; // x0
  unsigned __int64 v27; // x23
  unsigned __int64 v28; // x8
  bool v29; // cc
  __int64 v30; // x22
  char *v31; // x26
  unsigned __int64 v32; // x21
  unsigned __int64 v33; // x28
  int v34; // w24
  __int64 v35; // x28
  int v36; // w10
  __int64 v38; // x8
  char *v39; // x21
  __int64 v40; // x9
  _DWORD *v42; // x9
  char *v43; // x3
  unsigned __int64 v44; // x0
  char *v45; // x1
  unsigned __int64 v46; // x0
  __int64 v47; // x24
  int v48; // w10
  __int64 v50; // x8
  char *v51; // x21
  __int64 v52; // x9
  _DWORD *v54; // x9
  char *v55; // x3
  unsigned __int64 v56; // x0
  char *v57; // x1
  unsigned __int64 v58; // x0
  __int64 v59; // x9
  unsigned int v60; // w10
  unsigned __int64 v61; // x8
  __int64 v62; // x11
  unsigned __int8 *v63; // x10
  unsigned __int8 *v64; // x9
  unsigned __int8 *v65; // x11
  __int64 v66; // x20
  _OWORD *v67; // x0
  __int64 v68; // x8
  unsigned __int64 v69; // x9
  __int64 v70; // x9
  unsigned __int64 v71; // x8
  _OWORD *v72; // x9
  __int128 *v73; // x10
  __int128 v74; // t1
  __int64 v75; // x0
  __int64 v76; // x20
  int v77; // w10
  int v78; // w11
  __int64 v80; // x8
  __int64 v81; // x9
  _DWORD *v83; // x9
  char *v84; // x3
  __int64 v85; // x26
  _OWORD *v86; // x0
  __int64 v87; // x8
  unsigned __int64 v88; // x10
  unsigned __int64 v89; // x10
  unsigned __int64 v92; // [xsp+8h] [xbp-C8h]
  unsigned int v94; // [xsp+1Ch] [xbp-B4h]
  unsigned __int64 v95; // [xsp+20h] [xbp-B0h]
  char *v96; // [xsp+28h] [xbp-A8h]
  char *v97; // [xsp+30h] [xbp-A0h]
  __int64 v98; // [xsp+38h] [xbp-98h]
  unsigned __int64 v99; // [xsp+40h] [xbp-90h]
  char *v100; // [xsp+48h] [xbp-88h]
  unsigned int v101; // [xsp+50h] [xbp-80h]
  unsigned int v103; // [xsp+60h] [xbp-70h]
  unsigned int v104; // [xsp+64h] [xbp-6Ch]
  __int64 v105; // [xsp+68h] [xbp-68h]
  unsigned __int64 v106; // [xsp+70h] [xbp-60h]
  __int64 v107; // [xsp+78h] [xbp-58h] BYREF

  v5 = a4;
  v6 = &a4[a5];
  v7 = *(_QWORD *)(a1 + 16);
  v9 = *(unsigned int *)(a1 + 24);
  v8 = *(unsigned int *)(a1 + 28);
  v105 = *(_QWORD *)(a1 + 8);
  v10 = *(_DWORD *)(a1 + 256);
  v11 = *(_DWORD *)(a1 + 272);
  if ( v11 >= 6 )
    v11 = 6;
  if ( v11 <= 4 )
    v11 = 4;
  v103 = v11;
  v12 = *a3;
  v13 = a3[1];
  *(_DWORD *)(a1 + 300) = 0;
  v99 = v105 + v9;
  if ( (char *)(v105 + v9) == a4 )
    v14 = a4 + 1;
  else
    v14 = a4;
  v106 = (unsigned __int64)&a4[a5 - 8];
  if ( (unsigned __int64)v14 < v106 )
  {
    v15 = (_DWORD *)a1;
    v97 = (char *)(v7 + v9);
    v98 = v7;
    v92 = v7 + v8;
    v104 = 1 << v10;
    v95 = (unsigned __int64)(v6 - 32);
    v100 = &a4[a5];
    v101 = v9;
    while ( 1 )
    {
      v16 = (_DWORD)v14 - v105;
      v17 = (_DWORD)v14 - v105 + 1;
      v18 = v17 - v104;
      if ( v17 - v15[7] <= v104 || v15[10] != 0 )
        v18 = v15[7];
      v20 = (unsigned int)(v17 - v12);
      v21 = (unsigned int)v20 >= (unsigned int)v9 ? v105 : v7;
      v22 = (unsigned int)v12 > v17 - v18 || (unsigned int)(v20 - v9) > 0xFFFFFFFC;
      if ( v22 || (v23 = (_DWORD *)(v21 + v20), *(_DWORD *)(v14 + 1) != *v23) )
      {
        v25 = 0;
      }
      else
      {
        v24 = (unsigned int)v20 >= v101 ? v6 : v97;
        v25 = sub_1004ECFC8(v14 + 5, v23 + 1, v6, v24, v99) + 4;
      }
      v107 = 999999999;
      if ( v103 == 6 )
        v26 = sub_1005071F4(v15, v14, v6, &v107);
      else
        v26 = v103 == 5 ? sub_100507188(v15, v14, v6, &v107) : sub_10050711C(v15, v14, v6, &v107);
      v27 = v26 <= v25 ? v25 : v26;
      if ( v27 >= 4 )
        break;
      v28 = v14 - v5;
      v14 += ((unsigned __int64)(v14 - v5) >> 8) + 1;
      v15[75] = v28 > 0x8FF;
      v7 = v98;
      LODWORD(v9) = v101;
LABEL_158:
      if ( (unsigned __int64)v14 >= v106 )
        goto LABEL_159;
    }
    v94 = v13;
    v29 = v26 > v25;
    if ( v26 <= v25 )
      v30 = 1;
    else
      v30 = v107;
    if ( v29 )
      v31 = v14;
    else
      v31 = v14 + 1;
    v96 = v31;
    v32 = v30;
    v33 = v27;
    if ( (unsigned __int64)v14 < v106 )
    {
      do
      {
        v31 = v14 + 1;
        v34 = v16 + 1;
        if ( v30 )
        {
          v35 = a1;
          v36 = v34 - v104;
          if ( v34 - *(_DWORD *)(a1 + 28) <= v104 || *(_DWORD *)(a1 + 40) != 0 )
            v36 = *(_DWORD *)(a1 + 28);
          v38 = (unsigned int)(v34 - v12);
          v39 = v100;
          v40 = v105;
          if ( (unsigned int)v38 < v101 )
            v40 = v98;
          if ( (unsigned int)v12 <= v34 - v36 && (unsigned int)v38 - v101 <= 0xFFFFFFFC )
          {
            v42 = (_DWORD *)(v40 + v38);
            if ( *(_DWORD *)v31 == *v42 )
            {
              v43 = (unsigned int)v38 >= v101 ? v100 : v97;
              v44 = sub_1004ECFC8(v14 + 5, v42 + 1, v100, v43, v99);
              if ( v44 <= 0xFFFFFFFFFFFFFFFBLL && 3 * ((int)v44 + 4) > (int)(__clz(v30) + 3 * v27 - 30) )
              {
                v96 = v14 + 1;
                v30 = 1;
                v27 = v44 + 4;
              }
            }
          }
        }
        else
        {
          v39 = v100;
          v35 = a1;
        }
        v107 = 999999999;
        v45 = v14 + 1;
        if ( v103 == 6 )
        {
          v46 = sub_1005071F4(v35, v45, v39, &v107);
        }
        else if ( v103 == 5 )
        {
          v46 = sub_100507188(v35, v45, v39, &v107);
        }
        else
        {
          v46 = sub_10050711C(v35, v45, v39, &v107);
        }
        v33 = v46;
        if ( v46 < 4 || (v32 = v107, (int)(__clz(v107) + 4 * v46 - 31) <= (int)(__clz(v30) + 4 * v27 - 27)) )
        {
          if ( (unsigned __int64)v31 >= v106 )
            goto LABEL_103;
          v31 = v14 + 2;
          v16 += 2;
          if ( v30 )
          {
            v47 = a1;
            v48 = v16 - v104;
            if ( v16 - *(_DWORD *)(a1 + 28) <= v104 || *(_DWORD *)(a1 + 40) != 0 )
              v48 = *(_DWORD *)(a1 + 28);
            v50 = (unsigned int)(v16 - v12);
            v51 = v100;
            v52 = v105;
            if ( (unsigned int)v50 < v101 )
              v52 = v98;
            if ( (unsigned int)v12 <= v16 - v48 && (unsigned int)v50 - v101 <= 0xFFFFFFFC )
            {
              v54 = (_DWORD *)(v52 + v50);
              if ( *(_DWORD *)v31 == *v54 )
              {
                v55 = (unsigned int)v50 >= v101 ? v100 : v97;
                v56 = sub_1004ECFC8(v14 + 6, v54 + 1, v100, v55, v99);
                if ( v56 <= 0xFFFFFFFFFFFFFFFBLL && (int)(__clz(v30) + 4 * v27 - 30) < 4 * ((int)v56 + 4) )
                {
                  v96 = v14 + 2;
                  v30 = 1;
                  v27 = v56 + 4;
                }
              }
            }
          }
          else
          {
            v51 = v100;
            v47 = a1;
          }
          v107 = 999999999;
          v57 = v14 + 2;
          if ( v103 == 6 )
            v58 = sub_1005071F4(v47, v57, v51, &v107);
          else
            v58 = v103 == 5 ? sub_100507188(v47, v57, v51, &v107) : sub_10050711C(v47, v57, v51, &v107);
          v33 = v58;
          if ( v58 < 4 || (v32 = v107, (int)(__clz(v107) + 4 * v58 - 31) <= (int)(__clz(v30) + 4 * v27 - 24)) )
          {
LABEL_103:
            v31 = v96;
            v32 = v30;
            v33 = v27;
            break;
          }
        }
        else
        {
          ++v16;
        }
        v14 = v31;
        v27 = v33;
        v30 = v32;
        v96 = v31;
      }
      while ( (unsigned __int64)v31 < v106 );
    }
    if ( v32 <= 3 )
    {
      v7 = v98;
    }
    else
    {
      v59 = v105;
      v60 = (_DWORD)v31 - (v32 + v105) + 3;
      v7 = v98;
      v61 = v99;
      if ( v101 > v60 )
      {
        v59 = v98;
        v61 = v92;
      }
      if ( v31 > v5 && v59 + (unsigned __int64)v60 > v61 )
      {
        v62 = v60;
        v63 = (unsigned __int8 *)(v31 - 1);
        v64 = (unsigned __int8 *)(v59 + v62 - 1);
        while ( *v63 == *v64 )
        {
          ++v33;
          v65 = v63 - 1;
          if ( v63 > (unsigned __int8 *)v5 )
          {
            --v63;
            v22 = (unsigned __int64)v64-- > v61;
            if ( v22 )
              continue;
          }
          v31 = (char *)(v65 + 1);
          goto LABEL_116;
        }
        v31 = (char *)(v63 + 1);
      }
LABEL_116:
      v94 = v12;
      v12 = (unsigned int)(v32 - 3);
    }
    v66 = v31 - v5;
    v67 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v31 <= v95 )
    {
      *v67 = *(_OWORD *)v5;
      v70 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v66 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v70 + v66;
        v68 = *(_QWORD *)(a2 + 8);
        goto LABEL_127;
      }
      *(_OWORD *)(v70 + 16) = *((_OWORD *)v5 + 1);
      if ( v66 >= 33 )
      {
        v71 = v70 + v66;
        v72 = (_OWORD *)(v70 + 32);
        v73 = (__int128 *)(v5 + 48);
        do
        {
          *v72 = *(v73 - 1);
          v74 = *v73;
          v73 += 2;
          v72[1] = v74;
          v72 += 2;
        }
        while ( (unsigned __int64)v72 < v71 );
      }
    }
    else
    {
      sub_1004DD840(v67, v5, v31);
    }
    *(_QWORD *)(a2 + 24) += v66;
    v68 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v66 >= 0x10000 )
    {
      v69 = (unsigned __int64)(v68 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v69;
    }
LABEL_127:
    *(_WORD *)(v68 + 4) = v66;
    *(_DWORD *)v68 = v32;
    if ( v33 - 3 >= 0x10000 )
    {
      v89 = (unsigned __int64)(v68 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 2;
      *(_DWORD *)(a2 + 76) = v89;
    }
    *(_WORD *)(v68 + 6) = v33 - 3;
    *(_QWORD *)(a2 + 8) = v68 + 8;
    LODWORD(v9) = v101;
    if ( *(_DWORD *)(a1 + 300) )
      *(_DWORD *)(a1 + 300) = 0;
    v5 = &v31[v33];
    if ( (unsigned __int64)&v31[v33] <= v106 )
    {
      v75 = v12;
      v76 = v94;
      v6 = v100;
      v15 = (_DWORD *)a1;
      while ( 1 )
      {
        v12 = v76;
        v76 = v75;
        v77 = (_DWORD)v5 - v105;
        v78 = (_DWORD)v5 - v105 - v104;
        if ( (int)v5 - (int)v105 - *(_DWORD *)(a1 + 28) <= v104 || *(_DWORD *)(a1 + 40) != 0 )
          v78 = *(_DWORD *)(a1 + 28);
        v80 = (unsigned int)(v77 - v12);
        v81 = (unsigned int)v80 >= v101 ? v105 : v7;
        if ( (unsigned int)v12 > v77 - v78 || (unsigned int)v80 - v101 > 0xFFFFFFFC )
          break;
        v83 = (_DWORD *)(v81 + v80);
        if ( *(_DWORD *)v5 != *v83 )
          break;
        if ( (unsigned int)v80 >= v101 )
          v84 = v100;
        else
          v84 = v97;
        v85 = sub_1004ECFC8(v5 + 4, v83 + 1, v100, v84, v99);
        v86 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v5 <= v95 )
          *v86 = *(_OWORD *)v5;
        else
          sub_1004DD840(v86, v5, v5);
        v87 = *(_QWORD *)(a2 + 8);
        *(_WORD *)(v87 + 4) = 0;
        *(_DWORD *)v87 = 1;
        if ( (unsigned __int64)(v85 + 1) >= 0x10000 )
        {
          v88 = (unsigned __int64)(v87 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v88;
        }
        *(_WORD *)(v87 + 6) = v85 + 1;
        v5 += v85 + 4;
        *(_QWORD *)(a2 + 8) = v87 + 8;
        v75 = v12;
        v13 = v76;
        v14 = v5;
        if ( (unsigned __int64)v5 > v106 )
          goto LABEL_158;
      }
      v13 = v12;
      v12 = v75;
      v14 = v5;
    }
    else
    {
      v14 = &v31[v33];
      v6 = v100;
      v15 = (_DWORD *)a1;
      v13 = v94;
    }
    goto LABEL_158;
  }
LABEL_159:
  *a3 = v12;
  a3[1] = v13;
  return v6 - v5;
}
