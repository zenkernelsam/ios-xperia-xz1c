// _ZSTD_compressBlock_greedy_extDict @ 0x1004ff6e0
__int64 __fastcall ZSTD_compressBlock_greedy_extDict(__int64 a1, __int64 a2, unsigned int *a3, char *a4, __int64 a5)
{
  char *v5; // x25
  char *v6; // x13
  __int64 v7; // x14
  __int64 v8; // x23
  __int64 v9; // x9
  __int64 v10; // x15
  int v11; // w8
  unsigned int v12; // w10
  __int64 v13; // x19
  __int64 v14; // x24
  char *v15; // x28
  unsigned int v18; // w20
  char *v19; // x26
  int v20; // w10
  int v21; // w11
  __int64 v23; // x8
  __int64 v24; // x9
  bool v25; // cc
  _DWORD *v26; // x9
  char *v27; // x3
  __int64 v28; // x27
  int v29; // w13
  unsigned __int64 v30; // x0
  unsigned __int64 v31; // x8
  unsigned int v32; // w10
  __int64 v33; // x9
  unsigned __int64 v34; // x8
  __int64 v35; // x11
  unsigned __int8 *v36; // x10
  unsigned __int8 *v37; // x9
  unsigned __int8 *v38; // x11
  __int64 v39; // x28
  _OWORD *v40; // x0
  char *v41; // x1
  int v42; // w25
  __int64 v43; // x8
  unsigned __int64 v44; // x9
  __int64 v45; // x9
  unsigned __int64 v46; // x8
  _OWORD *v47; // x9
  __int128 *v48; // x10
  __int128 v49; // t1
  __int64 v50; // x0
  __int64 v51; // x27
  int v52; // w10
  int v53; // w11
  __int64 v55; // x8
  __int64 v56; // x9
  _DWORD *v58; // x9
  char *v59; // x3
  __int64 v60; // x26
  _OWORD *v61; // x0
  __int64 v62; // x8
  unsigned __int64 v63; // x10
  unsigned __int64 v64; // x10
  unsigned __int64 v67; // [xsp+10h] [xbp-A0h]
  unsigned int v68; // [xsp+1Ch] [xbp-94h]
  char *v69; // [xsp+20h] [xbp-90h]
  unsigned __int64 v70; // [xsp+28h] [xbp-88h]
  unsigned __int64 v71; // [xsp+30h] [xbp-80h]
  char *v72; // [xsp+38h] [xbp-78h]
  unsigned int v73; // [xsp+40h] [xbp-70h]
  __int64 v74; // [xsp+48h] [xbp-68h]
  unsigned __int64 v75; // [xsp+50h] [xbp-60h]
  unsigned __int64 v76; // [xsp+58h] [xbp-58h] BYREF

  v5 = a4;
  v6 = &a4[a5];
  v8 = *(_QWORD *)(a1 + 8);
  v7 = *(_QWORD *)(a1 + 16);
  v10 = *(unsigned int *)(a1 + 24);
  v9 = *(unsigned int *)(a1 + 28);
  v11 = *(_DWORD *)(a1 + 256);
  v12 = *(_DWORD *)(a1 + 272);
  if ( v12 >= 6 )
    v12 = 6;
  if ( v12 <= 4 )
    v12 = 4;
  v14 = *a3;
  v13 = a3[1];
  *(_DWORD *)(a1 + 300) = 0;
  v70 = v8 + v10;
  if ( (char *)(v8 + v10) == a4 )
    v15 = a4 + 1;
  else
    v15 = a4;
  v75 = (unsigned __int64)&a4[a5 - 8];
  if ( (unsigned __int64)v15 < v75 )
  {
    v68 = v12;
    v69 = (char *)(v7 + v10);
    v67 = v7 + v9;
    v18 = 1 << v11;
    v71 = (unsigned __int64)(v6 - 32);
    v72 = &a4[a5];
    v73 = v10;
    v74 = v7;
    while ( 1 )
    {
      v19 = v15 + 1;
      v20 = (_DWORD)v15 - v8 + 1;
      v21 = v20 - v18;
      if ( v20 - *(_DWORD *)(a1 + 28) <= v18 || *(_DWORD *)(a1 + 40) != 0 )
        v21 = *(_DWORD *)(a1 + 28);
      v23 = (unsigned int)(v20 - v14);
      if ( (unsigned int)v23 >= (unsigned int)v10 )
        v24 = v8;
      else
        v24 = v7;
      v25 = (unsigned int)v14 > v20 - v21 || (unsigned int)(v23 - v10) > 0xFFFFFFFC;
      if ( !v25 )
      {
        v26 = (_DWORD *)(v24 + v23);
        if ( *(_DWORD *)v19 == *v26 )
        {
          if ( (unsigned int)v23 >= (unsigned int)v10 )
            v27 = v6;
          else
            v27 = v69;
          v28 = sub_1004ECFC8(v15 + 5, v26 + 1, v6, v27, v70) + 4;
          v29 = 1;
          goto LABEL_52;
        }
      }
      v76 = 999999999;
      if ( v68 == 6 )
        v30 = sub_100506E18(a1, v15, v6, &v76);
      else
        v30 = v68 == 5 ? sub_100506B14(a1, v15, v6, &v76) : sub_100506818(a1, v15, v6, &v76);
      v28 = v30;
      if ( v30 )
      {
        v19 = v15;
        v29 = v76;
      }
      else
      {
        v29 = 1;
      }
      if ( v30 > 3 )
        break;
      v31 = v15 - v5;
      v15 += ((unsigned __int64)(v15 - v5) >> 8) + 1;
      *(_DWORD *)(a1 + 300) = v31 > 0x8FF;
LABEL_92:
      v7 = v74;
      v6 = v72;
      LODWORD(v10) = v73;
      if ( (unsigned __int64)v15 >= v75 )
        goto LABEL_93;
    }
    if ( v76 >= 4 )
    {
      v32 = (_DWORD)v15 - v8 - v76 + 3;
      if ( v73 <= v32 )
        v33 = v8;
      else
        v33 = v74;
      v34 = v70;
      if ( v73 > v32 )
        v34 = v67;
      if ( v15 > v5 && v33 + (unsigned __int64)v32 > v34 )
      {
        v35 = v32;
        v36 = (unsigned __int8 *)(v19 - 1);
        v37 = (unsigned __int8 *)(v33 + v35 - 1);
        while ( *v36 == *v37 )
        {
          ++v28;
          v38 = v36 - 1;
          if ( v36 > (unsigned __int8 *)v5 )
          {
            --v36;
            v25 = (unsigned __int64)v37-- > v34;
            if ( v25 )
              continue;
          }
          v19 = (char *)(v38 + 1);
          goto LABEL_51;
        }
        v19 = (char *)(v36 + 1);
      }
LABEL_51:
      v13 = v14;
      v14 = (unsigned int)(v29 - 3);
    }
LABEL_52:
    v39 = v19 - v5;
    v40 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v19 <= v71 )
    {
      *v40 = *(_OWORD *)v5;
      v45 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v39 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v45 + v39;
        v43 = *(_QWORD *)(a2 + 8);
LABEL_62:
        *(_WORD *)(v43 + 4) = v39;
        *(_DWORD *)v43 = v29;
        if ( (unsigned __int64)(v28 - 3) >= 0x10000 )
        {
          v64 = (unsigned __int64)(v43 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v64;
        }
        *(_WORD *)(v43 + 6) = v28 - 3;
        *(_QWORD *)(a2 + 8) = v43 + 8;
        if ( *(_DWORD *)(a1 + 300) )
          *(_DWORD *)(a1 + 300) = 0;
        v5 = &v19[v28];
        if ( (unsigned __int64)&v19[v28] <= v75 )
        {
          v50 = v14;
          v51 = v13;
          while ( 1 )
          {
            v14 = v51;
            v51 = v50;
            v52 = (_DWORD)v5 - v8;
            v53 = (_DWORD)v5 - v8 - v18;
            if ( (int)v5 - (int)v8 - *(_DWORD *)(a1 + 28) <= v18 || *(_DWORD *)(a1 + 40) != 0 )
              v53 = *(_DWORD *)(a1 + 28);
            v55 = (unsigned int)(v52 - v14);
            v56 = v74;
            if ( (unsigned int)v55 >= v73 )
              v56 = v8;
            if ( (unsigned int)v14 > v52 - v53 || (unsigned int)v55 - v73 > 0xFFFFFFFC )
              break;
            v58 = (_DWORD *)(v56 + v55);
            if ( *(_DWORD *)v5 != *v58 )
              break;
            if ( (unsigned int)v55 >= v73 )
              v59 = v72;
            else
              v59 = v69;
            v60 = sub_1004ECFC8(v5 + 4, v58 + 1, v72, v59, v70);
            v61 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v71 )
              *v61 = *(_OWORD *)v5;
            else
              sub_1004DD840(v61, v5, v5);
            v62 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v62 + 4) = 0;
            *(_DWORD *)v62 = 1;
            if ( (unsigned __int64)(v60 + 1) >= 0x10000 )
            {
              v63 = (unsigned __int64)(v62 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v63;
            }
            *(_WORD *)(v62 + 6) = v60 + 1;
            v5 += v60 + 4;
            *(_QWORD *)(a2 + 8) = v62 + 8;
            v50 = v14;
            v13 = v51;
            v15 = v5;
            if ( (unsigned __int64)v5 > v75 )
              goto LABEL_92;
          }
          v13 = v14;
          v14 = v50;
        }
        v15 = v5;
        goto LABEL_92;
      }
      *(_OWORD *)(v45 + 16) = *((_OWORD *)v5 + 1);
      if ( v39 >= 33 )
      {
        v46 = v45 + v39;
        v47 = (_OWORD *)(v45 + 32);
        v48 = (__int128 *)(v5 + 48);
        do
        {
          *v47 = *(v48 - 1);
          v49 = *v48;
          v48 += 2;
          v47[1] = v49;
          v47 += 2;
        }
        while ( (unsigned __int64)v47 < v46 );
      }
    }
    else
    {
      v41 = v5;
      v42 = v29;
      sub_1004DD840(v40, v41, v19);
      v29 = v42;
    }
    *(_QWORD *)(a2 + 24) += v39;
    v43 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v39 >= 0x10000 )
    {
      v44 = (unsigned __int64)(v43 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v44;
    }
    goto LABEL_62;
  }
LABEL_93:
  *a3 = v14;
  a3[1] = v13;
  return v6 - v5;
}
