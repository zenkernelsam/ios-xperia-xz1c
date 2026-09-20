// _ZSTD_compressBlock_lazy_dedicatedDictSearch @ 0x1004f802c
__int64 __fastcall ZSTD_compressBlock_lazy_dedicatedDictSearch(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        _OWORD *a4,
        __int64 a5)
{
  _OWORD *v5; // x25
  char *v6; // x22
  unsigned __int64 v7; // x27
  char *v8; // x21
  __int64 v9; // x20
  unsigned int v10; // w8
  __int64 v11; // x24
  char **v12; // x8
  char *v13; // x12
  char *v14; // x9
  _OWORD *v15; // x26
  __int64 v16; // x23
  __int64 v17; // x28
  __int64 v18; // x8
  char *v19; // x9
  char *v20; // x3
  unsigned __int64 v21; // x19
  unsigned __int64 v22; // x0
  unsigned __int64 v23; // x21
  unsigned __int64 v24; // x8
  unsigned int v25; // w8
  bool v26; // cc
  unsigned __int64 v27; // x19
  unsigned __int64 v28; // x8
  unsigned __int64 v29; // x27
  __int64 v30; // x20
  _DWORD *v31; // x28
  __int64 v32; // x8
  char *v33; // x9
  char *v34; // x3
  unsigned __int64 v35; // x0
  unsigned __int64 v36; // x0
  __int64 v37; // x28
  char *v38; // x10
  unsigned int v39; // w9
  unsigned __int64 v40; // x8
  char *v41; // x9
  unsigned __int8 *v42; // x10
  unsigned __int8 *v43; // x11
  __int64 v44; // x20
  _OWORD *v45; // x0
  __int64 v46; // x8
  unsigned __int64 v47; // x9
  __int64 v48; // x9
  unsigned __int64 v49; // x8
  _OWORD *v50; // x9
  __int128 *v51; // x10
  __int128 v52; // t1
  __int64 v53; // x0
  __int64 v54; // x19
  __int64 v55; // x8
  char *v56; // x9
  char *v57; // x9
  char *v58; // x3
  __int64 v59; // x26
  _OWORD *v60; // x0
  __int64 v61; // x8
  unsigned __int64 v62; // x10
  unsigned __int64 v63; // x10
  unsigned int *v65; // [xsp+0h] [xbp-100h]
  int v66; // [xsp+Ch] [xbp-F4h]
  int v67; // [xsp+10h] [xbp-F0h]
  int v68; // [xsp+14h] [xbp-ECh]
  unsigned __int64 v69; // [xsp+18h] [xbp-E8h]
  unsigned __int64 v71; // [xsp+28h] [xbp-D8h]
  unsigned int v72; // [xsp+38h] [xbp-C8h]
  unsigned int v73; // [xsp+3Ch] [xbp-C4h]
  char *v74; // [xsp+58h] [xbp-A8h]
  unsigned __int64 v75; // [xsp+60h] [xbp-A0h]
  char *v76; // [xsp+68h] [xbp-98h]
  char *v77; // [xsp+70h] [xbp-90h]
  unsigned int v79; // [xsp+84h] [xbp-7Ch]
  unsigned __int64 v80; // [xsp+88h] [xbp-78h]
  char *v81; // [xsp+90h] [xbp-70h]
  unsigned int v82; // [xsp+98h] [xbp-68h]
  _QWORD v83[2]; // [xsp+A0h] [xbp-60h] BYREF

  v5 = a4;
  v6 = (char *)a4 + a5;
  v7 = (unsigned __int64)a4 + a5 - 8;
  v8 = *(_QWORD *)(a1 + 8);
  v9 = *(unsigned int *)(a1 + 24);
  v10 = *(_DWORD *)(a1 + 272);
  if ( v10 >= 6 )
    v10 = 6;
  if ( v10 <= 4 )
    v10 = 4;
  v79 = v10;
  v11 = *a3;
  v73 = a3[1];
  v12 = *(char ***)(a1 + 248);
  v13 = v12[1];
  v14 = *v12;
  v80 = v8 + v9;
  v71 = (unsigned __int64)&v13[*((unsigned int *)v12 + 6)];
  if ( (_DWORD)a4 - ((_DWORD)v8 + (_DWORD)v9) - (_DWORD)v71 + (unsigned int)*v12 )
    v15 = a4;
  else
    v15 = (_OWORD *)((char *)a4 + 1);
  *(_DWORD *)(a1 + 300) = 0;
  if ( (unsigned __int64)v15 < v7 )
  {
    v16 = a2;
    v17 = a1;
    v65 = a3;
    v75 = (unsigned __int64)(v6 - 32);
    v76 = v14;
    v69 = (unsigned __int64)a4 + a5 - 8;
    v68 = 1 - (v9 + v8);
    v67 = -(int)v8;
    v66 = (_DWORD)v14 - v9 - (_DWORD)v13 - v8 + 1;
    v72 = v9 + (_DWORD)v13 - (_DWORD)v14;
    v74 = &v13[-v72];
    v81 = v8;
    v77 = v13;
    v82 = v9;
    while ( 1 )
    {
      v18 = (unsigned int)((_DWORD)v15 - v8 - v11 + 1);
      v19 = &v13[(unsigned int)v18 - v72];
      if ( (unsigned int)v18 >= (unsigned int)v9 )
        v19 = (char *)(v8 + v18);
      if ( (unsigned int)(v18 - v9) <= 0xFFFFFFFC && *(_DWORD *)v19 == *(_DWORD *)((char *)v15 + 1) )
      {
        v20 = (unsigned int)v18 >= v82 ? v6 : v76;
        v21 = sub_1004ECFC8((char *)v15 + 5, v19 + 4, v6, v20, v80) + 4;
      }
      else
      {
        v21 = 0;
      }
      v83[0] = 999999999;
      if ( v79 == 6 )
        v22 = sub_10050F7E0(v17, v15, v6, v83);
      else
        v22 = v79 == 5 ? sub_10050F390(v17, v15, v6, v83) : sub_10050EF44(v17, v15, v6, v83);
      v23 = v22 <= v21 ? v21 : v22;
      if ( v23 >= 4 )
        break;
      v24 = (char *)v15 - (char *)v5;
      v15 = (_OWORD *)((char *)v15 + ((unsigned __int64)((char *)v15 - (char *)v5) >> 8) + 1);
      *(_DWORD *)(v17 + 300) = v24 > 0x7FF;
      v8 = v81;
      LODWORD(v9) = v82;
      v25 = v73;
LABEL_101:
      v73 = v25;
      v13 = v77;
      if ( (unsigned __int64)v15 >= v7 )
      {
        a3 = v65;
        goto LABEL_103;
      }
    }
    v26 = v22 > v21;
    if ( v22 <= v21 )
      v27 = 1;
    else
      v27 = v83[0];
    v28 = v7;
    if ( v26 )
      v29 = (unsigned __int64)v15;
    else
      v29 = (unsigned __int64)v15 + 1;
    if ( (unsigned __int64)v15 < v28 )
    {
      v30 = 0;
      while ( 1 )
      {
        v31 = (_DWORD *)((char *)v15 + v30 + 1);
        v32 = (unsigned int)(v67 + (_DWORD)v15 - v11 + v30 + 1);
        v33 = &v77[(unsigned int)(v66 + (_DWORD)v15 - v11 + v30)];
        if ( (unsigned int)v32 >= v82 )
          v33 = (char *)(v81 + v32);
        if ( (unsigned int)(v68 + (_DWORD)v15 - v11 + v30) <= 0xFFFFFFFC && *(_DWORD *)v33 == *v31 )
        {
          v34 = (unsigned int)v32 >= v82 ? v6 : v76;
          v35 = sub_1004ECFC8((char *)v15 + v30 + 5, v33 + 4, v6, v34, v80);
          if ( v35 <= 0xFFFFFFFFFFFFFFFBLL && 3 * ((int)v35 + 4) > (int)(__clz(v27) + 3 * v23 - 30) )
          {
            v29 = (unsigned __int64)v15 + v30 + 1;
            v27 = 1;
            v23 = v35 + 4;
          }
        }
        v83[0] = 999999999;
        if ( v79 == 6 )
          v36 = sub_10050F7E0(a1, (char *)v15 + v30 + 1, v6, v83);
        else
          v36 = v79 == 5
              ? sub_10050F390(a1, (char *)v15 + v30 + 1, v6, v83)
              : sub_10050EF44(a1, (char *)v15 + v30 + 1, v6, v83);
        if ( v36 < 4 || (int)(__clz(v83[0]) + 4 * v36 - 31) <= (int)(__clz(v27) + 4 * v23 - 27) )
          break;
        ++v30;
        v23 = v36;
        v27 = v83[0];
        v29 = (unsigned __int64)v31;
        if ( v69 - (_QWORD)v15 == v30 )
        {
          v29 = (unsigned __int64)v15 + v30;
          v27 = v83[0];
          v23 = v36;
          break;
        }
      }
      v16 = a2;
    }
    v37 = v73;
    if ( v27 > 3 )
    {
      v38 = (char *)v81;
      v39 = v29 - (v27 + v81) + 3;
      v40 = v80;
      if ( v82 > v39 )
      {
        v40 = v71;
        v38 = v74;
      }
      if ( v29 > (unsigned __int64)v5 && (unsigned __int64)&v38[v39] > v40 )
      {
        v41 = (unsigned __int8 *)&v38[v39 - 1];
        v42 = (unsigned __int8 *)(v29 - 1);
        while ( *v42 == *v41 )
        {
          ++v23;
          v43 = v42 - 1;
          if ( v42 > (unsigned __int8 *)v5 )
          {
            --v42;
            v26 = (unsigned __int64)v41-- > v40;
            if ( v26 )
              continue;
          }
          v29 = (unsigned __int64)(v43 + 1);
          goto LABEL_68;
        }
        v29 = (unsigned __int64)(v42 + 1);
      }
LABEL_68:
      v37 = v11;
      v11 = (unsigned int)(v27 - 3);
    }
    v44 = v29 - (_QWORD)v5;
    v45 = *(_OWORD **)(v16 + 24);
    if ( v29 <= v75 )
    {
      *v45 = *v5;
      v48 = *(_QWORD *)(v16 + 24);
      if ( (unsigned __int64)v44 <= 0x10 )
      {
        *(_QWORD *)(v16 + 24) = v48 + v44;
        v46 = *(_QWORD *)(v16 + 8);
        goto LABEL_79;
      }
      *(_OWORD *)(v48 + 16) = v5[1];
      if ( v44 >= 33 )
      {
        v49 = v48 + v44;
        v50 = (_OWORD *)(v48 + 32);
        v51 = v5 + 3;
        do
        {
          *v50 = *(v51 - 1);
          v52 = *v51;
          v51 += 2;
          v50[1] = v52;
          v50 += 2;
        }
        while ( (unsigned __int64)v50 < v49 );
      }
    }
    else
    {
      sub_1004DD840(v45, v5, v29);
    }
    *(_QWORD *)(v16 + 24) += v44;
    v46 = *(_QWORD *)(v16 + 8);
    if ( (unsigned __int64)v44 >= 0x10000 )
    {
      v47 = (unsigned __int64)(v46 - *(_QWORD *)v16) >> 3;
      *(_DWORD *)(v16 + 72) = 1;
      *(_DWORD *)(v16 + 76) = v47;
    }
LABEL_79:
    *(_WORD *)(v46 + 4) = v44;
    *(_DWORD *)v46 = v27;
    if ( v23 - 3 >= 0x10000 )
    {
      v63 = (unsigned __int64)(v46 - *(_QWORD *)v16) >> 3;
      *(_DWORD *)(v16 + 72) = 2;
      *(_DWORD *)(v16 + 76) = v63;
    }
    *(_WORD *)(v46 + 6) = v23 - 3;
    *(_QWORD *)(v16 + 8) = v46 + 8;
    LODWORD(v9) = v82;
    if ( *(_DWORD *)(a1 + 300) )
      *(_DWORD *)(a1 + 300) = 0;
    v5 = (_OWORD *)(v29 + v23);
    v7 = v69;
    if ( (unsigned __int64)v5 <= v69 )
    {
      v53 = v11;
      v54 = v37;
      v8 = v81;
      v17 = a1;
      while ( 1 )
      {
        v11 = v54;
        v54 = v53;
        v55 = (unsigned int)((_DWORD)v5 - v81 - v11);
        v56 = v74;
        if ( (unsigned int)v55 >= v82 )
          v56 = (char *)v81;
        if ( (unsigned int)v55 - v82 > 0xFFFFFFFC )
          break;
        v57 = &v56[v55];
        if ( *v57 != *(_DWORD *)v5 )
          break;
        if ( (unsigned int)v55 >= v82 )
          v58 = v6;
        else
          v58 = v76;
        v59 = sub_1004ECFC8((char *)v5 + 4, v57 + 1, v6, v58, v80);
        v60 = *(_OWORD **)(v16 + 24);
        if ( (unsigned __int64)v5 <= v75 )
          *v60 = *v5;
        else
          sub_1004DD840(v60, v5, v5);
        v61 = *(_QWORD *)(v16 + 8);
        *(_WORD *)(v61 + 4) = 0;
        *(_DWORD *)v61 = 1;
        if ( (unsigned __int64)(v59 + 1) >= 0x10000 )
        {
          v62 = (unsigned __int64)(v61 - *(_QWORD *)v16) >> 3;
          *(_DWORD *)(v16 + 72) = 2;
          *(_DWORD *)(v16 + 76) = v62;
        }
        *(_WORD *)(v61 + 6) = v59 + 1;
        v5 = (_OWORD *)((char *)v5 + v59 + 4);
        *(_QWORD *)(v16 + 8) = v61 + 8;
        v53 = v11;
        v25 = v54;
        v15 = v5;
        if ( (unsigned __int64)v5 > v69 )
          goto LABEL_101;
      }
      v25 = v11;
      v11 = v53;
      v15 = v5;
    }
    else
    {
      v15 = v5;
      v8 = v81;
      v25 = v37;
      v17 = a1;
    }
    goto LABEL_101;
  }
LABEL_103:
  *a3 = v11;
  a3[1] = v73;
  return v6 - (char *)v5;
}
