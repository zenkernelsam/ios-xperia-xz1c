// _ZSTD_compressBlock_lazy2_dedicatedDictSearch @ 0x1004fb830
__int64 __fastcall ZSTD_compressBlock_lazy2_dedicatedDictSearch(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        char *a4,
        __int64 a5)
{
  char *v5; // x25
  char *v6; // x24
  char *v7; // x23
  __int64 v8; // x20
  unsigned int v9; // w8
  __int64 v10; // x22
  unsigned int v11; // w26
  char **v12; // x8
  char *v13; // x12
  char *v14; // x13
  char *v15; // x27
  __int64 v16; // x28
  __int64 v17; // x8
  char *v18; // x9
  char *v19; // x3
  unsigned __int64 v20; // x20
  unsigned __int64 v21; // x0
  unsigned __int64 v22; // x21
  unsigned __int64 v23; // x8
  bool v24; // cc
  __int64 v25; // x20
  char *v26; // x24
  char *v27; // x26
  unsigned __int64 v28; // x19
  unsigned __int64 v29; // x28
  __int64 v30; // x8
  char *v31; // x9
  char *v32; // x19
  __int64 v33; // x28
  char *v34; // x3
  unsigned __int64 v35; // x0
  unsigned int v36; // w9
  char *v37; // x1
  unsigned __int64 v38; // x0
  __int64 v39; // x8
  char *v40; // x9
  char *v41; // x19
  __int64 v42; // x28
  char *v43; // x3
  unsigned __int64 v44; // x0
  unsigned int v45; // w9
  char *v46; // x1
  unsigned __int64 v47; // x0
  unsigned int v48; // w9
  unsigned __int64 v49; // x8
  char *v50; // x10
  char *v51; // x9
  unsigned __int8 *v52; // x10
  unsigned __int8 *v53; // x11
  __int64 v54; // x20
  _OWORD *v55; // x0
  __int64 v56; // x8
  unsigned __int64 v57; // x9
  __int64 v58; // x9
  unsigned __int64 v59; // x8
  _OWORD *v60; // x9
  __int128 *v61; // x10
  __int128 v62; // t1
  __int64 v63; // x0
  __int64 v64; // x19
  __int64 v65; // x8
  char *v66; // x9
  char *v67; // x9
  char *v68; // x3
  __int64 v69; // x26
  _OWORD *v70; // x0
  __int64 v71; // x8
  unsigned __int64 v72; // x10
  unsigned __int64 v73; // x10
  unsigned int *v75; // [xsp+0h] [xbp-D0h]
  unsigned __int64 v76; // [xsp+8h] [xbp-C8h]
  unsigned int v78; // [xsp+1Ch] [xbp-B4h]
  char *v79; // [xsp+20h] [xbp-B0h]
  unsigned __int64 v80; // [xsp+28h] [xbp-A8h]
  char *v81; // [xsp+30h] [xbp-A0h]
  unsigned __int64 v82; // [xsp+38h] [xbp-98h]
  char *v83; // [xsp+40h] [xbp-90h]
  unsigned int v84; // [xsp+4Ch] [xbp-84h]
  char *v85; // [xsp+50h] [xbp-80h]
  unsigned int v87; // [xsp+64h] [xbp-6Ch]
  unsigned int v88; // [xsp+68h] [xbp-68h]
  unsigned __int64 v89; // [xsp+70h] [xbp-60h]
  __int64 v90; // [xsp+78h] [xbp-58h] BYREF

  v5 = a4;
  v6 = &a4[a5];
  v7 = *(_QWORD *)(a1 + 8);
  v8 = *(unsigned int *)(a1 + 24);
  v9 = *(_DWORD *)(a1 + 272);
  if ( v9 >= 6 )
    v9 = 6;
  if ( v9 <= 4 )
    v9 = 4;
  v87 = v9;
  v10 = *a3;
  v11 = a3[1];
  v12 = *(char ***)(a1 + 248);
  v14 = *v12;
  v13 = v12[1];
  v82 = v7 + v8;
  v76 = (unsigned __int64)&v13[*((unsigned int *)v12 + 6)];
  if ( (_DWORD)a4 - ((_DWORD)v7 + (_DWORD)v8) - (_DWORD)v76 + (unsigned int)*v12 )
    v15 = a4;
  else
    v15 = a4 + 1;
  *(_DWORD *)(a1 + 300) = 0;
  v89 = (unsigned __int64)&a4[a5 - 8];
  if ( (unsigned __int64)v15 < v89 )
  {
    v16 = a1;
    v75 = a3;
    v84 = v8 + (_DWORD)v13 - (_DWORD)v14;
    v79 = &v13[-v84];
    v80 = (unsigned __int64)(v6 - 32);
    v81 = v14;
    v88 = v8;
    v85 = v13;
    v83 = &a4[a5];
    while ( 1 )
    {
      v17 = (unsigned int)((_DWORD)v15 - v7 - v10 + 1);
      v18 = &v13[(unsigned int)v17 - v84];
      if ( (unsigned int)v17 >= (unsigned int)v8 )
        v18 = (char *)(v7 + v17);
      if ( (unsigned int)(v17 - v8) <= 0xFFFFFFFC && *(_DWORD *)v18 == *(_DWORD *)(v15 + 1) )
      {
        v19 = (unsigned int)v17 >= (unsigned int)v8 ? v6 : v81;
        v20 = sub_1004ECFC8(v15 + 5, v18 + 4, v6, v19, v82) + 4;
      }
      else
      {
        v20 = 0;
      }
      v90 = 999999999;
      if ( v87 == 6 )
        v21 = sub_10050F7E0(v16, v15, v6, &v90);
      else
        v21 = v87 == 5 ? sub_10050F390(v16, v15, v6, &v90) : sub_10050EF44(v16, v15, v6, &v90);
      v22 = v21 <= v20 ? v20 : v21;
      if ( v22 >= 4 )
        break;
      v23 = v15 - v5;
      v15 += ((unsigned __int64)(v15 - v5) >> 8) + 1;
      *(_DWORD *)(v16 + 300) = v23 > 0x7FF;
      LODWORD(v8) = v88;
LABEL_124:
      v13 = v85;
      if ( (unsigned __int64)v15 >= v89 )
      {
        a3 = v75;
        goto LABEL_126;
      }
    }
    v78 = v11;
    v24 = v21 > v20;
    if ( v21 <= v20 )
      v25 = 1;
    else
      v25 = v90;
    if ( v24 )
      v26 = v15;
    else
      v26 = v15 + 1;
    v27 = v26;
    v28 = v25;
    v29 = v22;
    if ( (unsigned __int64)v15 < v89 )
    {
      while ( 1 )
      {
        v27 = v15 + 1;
        v30 = (unsigned int)((_DWORD)v15 + 1 - v7 - v10);
        v31 = &v85[(unsigned int)v30 - v84];
        if ( (unsigned int)v30 >= v88 )
          v31 = (char *)(v7 + v30);
        if ( (unsigned int)v30 - v88 > 0xFFFFFFFC )
          break;
        v32 = v83;
        v33 = a1;
        if ( *(_DWORD *)v31 != *(_DWORD *)v27 )
          goto LABEL_47;
        v34 = (unsigned int)v30 >= v88 ? v83 : v81;
        v35 = sub_1004ECFC8(v15 + 5, v31 + 4, v83, v34, v82);
        if ( v35 > 0xFFFFFFFFFFFFFFFBLL )
          goto LABEL_47;
        v36 = v87;
        if ( 3 * ((int)v35 + 4) > (int)(__clz(v25) + 3 * v22 - 30) )
        {
          v26 = v15 + 1;
          v25 = 1;
          v22 = v35 + 4;
        }
LABEL_48:
        v90 = 999999999;
        v37 = v15 + 1;
        if ( v36 == 6 )
        {
          v38 = sub_10050F7E0(v33, v37, v32, &v90);
        }
        else if ( v36 == 5 )
        {
          v38 = sub_10050F390(v33, v37, v32, &v90);
        }
        else
        {
          v38 = sub_10050EF44(v33, v37, v32, &v90);
        }
        v29 = v38;
        if ( v38 >= 4 )
        {
          v28 = v90;
          if ( (int)(__clz(v90) + 4 * v38 - 31) > (int)(__clz(v25) + 4 * v22 - 27) )
            goto LABEL_75;
        }
        if ( (unsigned __int64)v27 >= v89 )
          goto LABEL_77;
        v27 = v15 + 2;
        v39 = (unsigned int)((_DWORD)v15 + 2 - v7 - v10);
        v40 = &v85[(unsigned int)v39 - v84];
        if ( (unsigned int)v39 >= v88 )
          v40 = (char *)(v7 + v39);
        if ( (unsigned int)v39 - v88 > 0xFFFFFFFC )
        {
          v41 = v83;
          v42 = a1;
LABEL_67:
          v45 = v87;
          goto LABEL_68;
        }
        v41 = v83;
        v42 = a1;
        if ( *(_DWORD *)v40 != *(_DWORD *)v27 )
          goto LABEL_67;
        v43 = (unsigned int)v39 >= v88 ? v83 : v81;
        v44 = sub_1004ECFC8(v15 + 6, v40 + 4, v83, v43, v82);
        if ( v44 > 0xFFFFFFFFFFFFFFFBLL )
          goto LABEL_67;
        v45 = v87;
        if ( (int)(__clz(v25) + 4 * v22 - 30) < 4 * ((int)v44 + 4) )
        {
          v26 = v15 + 2;
          v25 = 1;
          v22 = v44 + 4;
        }
LABEL_68:
        v90 = 999999999;
        v46 = v15 + 2;
        if ( v45 == 6 )
        {
          v47 = sub_10050F7E0(v42, v46, v41, &v90);
        }
        else if ( v45 == 5 )
        {
          v47 = sub_10050F390(v42, v46, v41, &v90);
        }
        else
        {
          v47 = sub_10050EF44(v42, v46, v41, &v90);
        }
        v29 = v47;
        if ( v47 < 4 || (v28 = v90, (int)(__clz(v90) + 4 * v47 - 31) <= (int)(__clz(v25) + 4 * v22 - 24)) )
        {
LABEL_77:
          v27 = v26;
          v28 = v25;
          v29 = v22;
          goto LABEL_78;
        }
LABEL_75:
        v15 = v27;
        v22 = v29;
        v25 = v28;
        v26 = v27;
        if ( (unsigned __int64)v27 >= v89 )
          goto LABEL_78;
      }
      v32 = v83;
      v33 = a1;
LABEL_47:
      v36 = v87;
      goto LABEL_48;
    }
LABEL_78:
    if ( v28 > 3 )
    {
      v48 = (_DWORD)v27 - (v28 + v7) + 3;
      v49 = v82;
      if ( v88 > v48 )
        v49 = v76;
      v50 = v79;
      if ( v88 <= (int)v27 - ((int)v28 + (int)v7) + 3 )
        v50 = (char *)v7;
      if ( v27 > v5 && (unsigned __int64)&v50[v48] > v49 )
      {
        v51 = (unsigned __int8 *)&v50[v48 - 1];
        v52 = (unsigned __int8 *)(v27 - 1);
        while ( *v52 == *v51 )
        {
          ++v29;
          v53 = v52 - 1;
          if ( v52 > (unsigned __int8 *)v5 )
          {
            --v52;
            v24 = (unsigned __int64)v51-- > v49;
            if ( v24 )
              continue;
          }
          v27 = (char *)(v53 + 1);
          goto LABEL_91;
        }
        v27 = (char *)(v52 + 1);
      }
LABEL_91:
      v78 = v10;
      v10 = (unsigned int)(v28 - 3);
    }
    v54 = v27 - v5;
    v55 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v27 <= v80 )
    {
      *v55 = *(_OWORD *)v5;
      v58 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v54 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v58 + v54;
        v56 = *(_QWORD *)(a2 + 8);
        goto LABEL_102;
      }
      *(_OWORD *)(v58 + 16) = *((_OWORD *)v5 + 1);
      if ( v54 >= 33 )
      {
        v59 = v58 + v54;
        v60 = (_OWORD *)(v58 + 32);
        v61 = (__int128 *)(v5 + 48);
        do
        {
          *v60 = *(v61 - 1);
          v62 = *v61;
          v61 += 2;
          v60[1] = v62;
          v60 += 2;
        }
        while ( (unsigned __int64)v60 < v59 );
      }
    }
    else
    {
      sub_1004DD840(v55, v5, v27);
    }
    *(_QWORD *)(a2 + 24) += v54;
    v56 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v54 >= 0x10000 )
    {
      v57 = (unsigned __int64)(v56 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v57;
    }
LABEL_102:
    *(_WORD *)(v56 + 4) = v54;
    *(_DWORD *)v56 = v28;
    if ( v29 - 3 >= 0x10000 )
    {
      v73 = (unsigned __int64)(v56 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 2;
      *(_DWORD *)(a2 + 76) = v73;
    }
    *(_WORD *)(v56 + 6) = v29 - 3;
    *(_QWORD *)(a2 + 8) = v56 + 8;
    LODWORD(v8) = v88;
    if ( *(_DWORD *)(a1 + 300) )
      *(_DWORD *)(a1 + 300) = 0;
    v5 = &v27[v29];
    if ( (unsigned __int64)&v27[v29] <= v89 )
    {
      v63 = v10;
      v64 = v78;
      v6 = v83;
      v16 = a1;
      while ( 1 )
      {
        v10 = v64;
        v64 = v63;
        v65 = (unsigned int)((_DWORD)v5 - v7 - v10);
        v66 = v79;
        if ( (unsigned int)v65 >= v88 )
          v66 = (char *)v7;
        if ( (unsigned int)v65 - v88 > 0xFFFFFFFC )
          break;
        v67 = &v66[v65];
        if ( *v67 != *(_DWORD *)v5 )
          break;
        if ( (unsigned int)v65 >= v88 )
          v68 = v83;
        else
          v68 = v81;
        v69 = sub_1004ECFC8(v5 + 4, v67 + 1, v83, v68, v82);
        v70 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v5 <= v80 )
          *v70 = *(_OWORD *)v5;
        else
          sub_1004DD840(v70, v5, v5);
        v71 = *(_QWORD *)(a2 + 8);
        *(_WORD *)(v71 + 4) = 0;
        *(_DWORD *)v71 = 1;
        if ( (unsigned __int64)(v69 + 1) >= 0x10000 )
        {
          v72 = (unsigned __int64)(v71 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v72;
        }
        *(_WORD *)(v71 + 6) = v69 + 1;
        v5 += v69 + 4;
        *(_QWORD *)(a2 + 8) = v71 + 8;
        v63 = v10;
        v11 = v64;
        v15 = v5;
        if ( (unsigned __int64)v5 > v89 )
          goto LABEL_124;
      }
      v11 = v10;
      v10 = v63;
      v15 = v5;
    }
    else
    {
      v15 = &v27[v29];
      v6 = v83;
      v16 = a1;
      v11 = v78;
    }
    goto LABEL_124;
  }
LABEL_126:
  *a3 = v10;
  a3[1] = v11;
  return v6 - v5;
}
