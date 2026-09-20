// _ZSTD_compressBlock_greedy_dedicatedDictSearch @ 0x1004f5344
__int64 __fastcall ZSTD_compressBlock_greedy_dedicatedDictSearch(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        char *a4,
        __int64 a5)
{
  char *v5; // x25
  char *v6; // x20
  __int64 v7; // x22
  __int64 v8; // x23
  unsigned int v9; // w8
  __int64 v10; // x19
  __int64 v11; // x24
  __int64 *v12; // x8
  __int64 v13; // x12
  char *v14; // x13
  char *v15; // x28
  char *v17; // x26
  __int64 v18; // x8
  _DWORD *v19; // x9
  char *v20; // x3
  __int64 v21; // x27
  int v22; // w13
  unsigned __int64 v23; // x0
  unsigned __int64 v24; // x8
  unsigned int v25; // w9
  unsigned __int64 v26; // x8
  __int64 v27; // x10
  unsigned __int8 *v28; // x9
  unsigned __int8 *v29; // x10
  unsigned __int8 *v30; // x11
  __int64 v32; // x28
  _OWORD *v33; // x0
  char *v34; // x1
  int v35; // w25
  __int64 v36; // x11
  __int64 v37; // x8
  unsigned __int64 v38; // x9
  __int64 v39; // x9
  unsigned __int64 v40; // x8
  _OWORD *v41; // x9
  __int128 *v42; // x10
  __int128 v43; // t1
  __int64 v44; // x0
  __int64 v45; // x27
  __int64 v46; // x8
  __int64 v47; // x9
  _DWORD *v48; // x9
  char *v49; // x3
  __int64 v50; // x26
  _OWORD *v51; // x0
  __int64 v52; // x8
  unsigned __int64 v53; // x10
  unsigned __int64 v54; // x10
  unsigned int *v56; // [xsp+8h] [xbp-A8h]
  unsigned __int64 v57; // [xsp+10h] [xbp-A0h]
  unsigned int v58; // [xsp+18h] [xbp-98h]
  unsigned int v59; // [xsp+1Ch] [xbp-94h]
  __int64 v60; // [xsp+20h] [xbp-90h]
  char *v62; // [xsp+30h] [xbp-80h]
  __int64 v63; // [xsp+38h] [xbp-78h]
  __int64 v64; // [xsp+40h] [xbp-70h]
  unsigned __int64 v65; // [xsp+48h] [xbp-68h]
  unsigned __int64 v66; // [xsp+50h] [xbp-60h]
  unsigned __int64 v67; // [xsp+58h] [xbp-58h] BYREF

  v5 = a4;
  v6 = &a4[a5];
  v7 = *(_QWORD *)(a1 + 8);
  v8 = *(unsigned int *)(a1 + 24);
  v9 = *(_DWORD *)(a1 + 272);
  if ( v9 >= 6 )
    v9 = 6;
  if ( v9 <= 4 )
    v9 = 4;
  v58 = v9;
  v10 = *a3;
  v11 = a3[1];
  v12 = *(__int64 **)(a1 + 248);
  v14 = (char *)*v12;
  v13 = v12[1];
  v64 = v7 + v8;
  v57 = v13 + *((unsigned int *)v12 + 6);
  if ( (_DWORD)a4 - ((_DWORD)v7 + (_DWORD)v8) - (_DWORD)v57 + (unsigned int)*v12 )
    v15 = a4;
  else
    v15 = a4 + 1;
  *(_DWORD *)(a1 + 300) = 0;
  v66 = (unsigned __int64)&a4[a5 - 8];
  if ( (unsigned __int64)v15 < v66 )
  {
    v62 = v14;
    v56 = a3;
    v59 = v8 + v13 - (_DWORD)v14;
    v63 = v13 - v59;
    v65 = (unsigned __int64)(v6 - 32);
    v60 = v13;
    while ( 1 )
    {
      v17 = v15 + 1;
      v18 = (unsigned int)((_DWORD)v15 - v7 - v10 + 1);
      v19 = (_DWORD *)(v13 + (unsigned int)v18 - v59);
      if ( (unsigned int)v18 >= (unsigned int)v8 )
        v19 = (_DWORD *)(v7 + v18);
      if ( (unsigned int)(v18 - v8) <= 0xFFFFFFFC && *v19 == *(_DWORD *)v17 )
      {
        if ( (unsigned int)v18 >= (unsigned int)v8 )
          v20 = v6;
        else
          v20 = v62;
        v21 = sub_1004ECFC8(v15 + 5, v19 + 1, v6, v20, v64) + 4;
        v22 = 1;
        goto LABEL_42;
      }
      v67 = 999999999;
      if ( v58 == 6 )
        v23 = sub_10050F7E0(a1, v15, v6, &v67);
      else
        v23 = v58 == 5 ? sub_10050F390(a1, v15, v6, &v67) : sub_10050EF44(a1, v15, v6, &v67);
      v21 = v23;
      if ( v23 )
      {
        v17 = v15;
        v22 = v67;
      }
      else
      {
        v22 = 1;
      }
      if ( v23 > 3 )
        break;
      v24 = v15 - v5;
      v15 += ((unsigned __int64)(v15 - v5) >> 8) + 1;
      *(_DWORD *)(a1 + 300) = v24 > 0x7FF;
LABEL_74:
      v13 = v60;
      if ( (unsigned __int64)v15 >= v66 )
      {
        a3 = v56;
        goto LABEL_76;
      }
    }
    if ( v67 >= 4 )
    {
      v25 = (_DWORD)v15 - (v67 + v7) + 3;
      v26 = v7 + v8;
      if ( (unsigned int)v8 > v25 )
        v26 = v57;
      v27 = v63;
      if ( (unsigned int)v8 <= (int)v15 - ((int)v67 + (int)v7) + 3 )
        v27 = v7;
      if ( v15 > v5 && v27 + (unsigned __int64)v25 > v26 )
      {
        v28 = (unsigned __int8 *)(v27 + v25 - 1);
        v29 = (unsigned __int8 *)(v17 - 1);
        while ( *v29 == *v28 )
        {
          ++v21;
          v30 = v29 - 1;
          if ( v29 > (unsigned __int8 *)v5 )
          {
            --v29;
            if ( (unsigned __int64)v28-- > v26 )
              continue;
          }
          v17 = (char *)(v30 + 1);
          goto LABEL_41;
        }
        v17 = (char *)(v29 + 1);
      }
LABEL_41:
      v11 = v10;
      v10 = (unsigned int)(v22 - 3);
    }
LABEL_42:
    v32 = v17 - v5;
    v33 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v17 <= v65 )
    {
      *v33 = *(_OWORD *)v5;
      v39 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v32 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v39 + v32;
        v37 = *(_QWORD *)(a2 + 8);
        v36 = a1;
LABEL_52:
        *(_WORD *)(v37 + 4) = v32;
        *(_DWORD *)v37 = v22;
        if ( (unsigned __int64)(v21 - 3) >= 0x10000 )
        {
          v54 = (unsigned __int64)(v37 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v54;
        }
        *(_WORD *)(v37 + 6) = v21 - 3;
        *(_QWORD *)(a2 + 8) = v37 + 8;
        if ( *(_DWORD *)(v36 + 300) )
          *(_DWORD *)(v36 + 300) = 0;
        v5 = &v17[v21];
        if ( (unsigned __int64)&v17[v21] <= v66 )
        {
          v44 = v10;
          v45 = v11;
          while ( 1 )
          {
            v10 = v45;
            v45 = v44;
            v46 = (unsigned int)((_DWORD)v5 - v7 - v10);
            v47 = v63;
            if ( (unsigned int)v46 >= (unsigned int)v8 )
              v47 = v7;
            if ( (unsigned int)(v46 - v8) > 0xFFFFFFFC )
              break;
            v48 = (_DWORD *)(v47 + v46);
            if ( *v48 != *(_DWORD *)v5 )
              break;
            if ( (unsigned int)v46 >= (unsigned int)v8 )
              v49 = v6;
            else
              v49 = v62;
            v50 = sub_1004ECFC8(v5 + 4, v48 + 1, v6, v49, v64);
            v51 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v65 )
              *v51 = *(_OWORD *)v5;
            else
              sub_1004DD840(v51, v5, v5);
            v52 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v52 + 4) = 0;
            *(_DWORD *)v52 = 1;
            if ( (unsigned __int64)(v50 + 1) >= 0x10000 )
            {
              v53 = (unsigned __int64)(v52 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v53;
            }
            *(_WORD *)(v52 + 6) = v50 + 1;
            v5 += v50 + 4;
            *(_QWORD *)(a2 + 8) = v52 + 8;
            v44 = v10;
            v11 = v45;
            v15 = v5;
            if ( (unsigned __int64)v5 > v66 )
              goto LABEL_74;
          }
          v11 = v10;
          v10 = v44;
        }
        v15 = v5;
        goto LABEL_74;
      }
      *(_OWORD *)(v39 + 16) = *((_OWORD *)v5 + 1);
      v36 = a1;
      if ( v32 >= 33 )
      {
        v40 = v39 + v32;
        v41 = (_OWORD *)(v39 + 32);
        v42 = (__int128 *)(v5 + 48);
        do
        {
          *v41 = *(v42 - 1);
          v43 = *v42;
          v42 += 2;
          v41[1] = v43;
          v41 += 2;
        }
        while ( (unsigned __int64)v41 < v40 );
      }
    }
    else
    {
      v34 = v5;
      v35 = v22;
      sub_1004DD840(v33, v34, v17);
      v22 = v35;
      v36 = a1;
    }
    *(_QWORD *)(a2 + 24) += v32;
    v37 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v32 >= 0x10000 )
    {
      v38 = (unsigned __int64)(v37 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v38;
    }
    goto LABEL_52;
  }
LABEL_76:
  *a3 = v10;
  a3[1] = v11;
  return v6 - v5;
}
