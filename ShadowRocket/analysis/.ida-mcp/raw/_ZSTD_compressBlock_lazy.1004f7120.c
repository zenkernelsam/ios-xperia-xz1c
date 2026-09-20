// _ZSTD_compressBlock_lazy @ 0x1004f7120
unsigned __int64 __fastcall ZSTD_compressBlock_lazy(__int64 a1, __int64 a2, unsigned int *a3, char *a4, __int64 a5)
{
  char *v5; // x23
  unsigned __int64 v6; // x24
  unsigned __int64 v7; // x27
  __int64 v8; // x8
  __int64 v9; // x9
  unsigned int v10; // w10
  unsigned int v11; // w13
  char *v12; // x26
  int v13; // w8
  unsigned int v14; // w10
  unsigned int v16; // w8
  __int64 v17; // x20
  __int64 v18; // x22
  __int64 v19; // x25
  unsigned __int64 v20; // x14
  unsigned __int64 v21; // x21
  char *v22; // x8
  char *v23; // x10
  __int64 v24; // x11
  unsigned __int16 *v25; // x9
  __int64 v26; // x12
  __int64 v27; // t1
  __int64 v28; // x13
  __int64 v29; // t1
  unsigned __int64 v30; // x8
  unsigned __int64 v31; // x0
  unsigned __int64 v32; // x19
  unsigned __int64 v33; // x8
  __int64 v34; // x28
  char *v35; // x21
  unsigned __int16 *v36; // x20
  char *v37; // x25
  unsigned __int64 v38; // x2
  char *v39; // x8
  char *v40; // x10
  __int64 v41; // x10
  unsigned __int16 *v42; // x9
  __int64 v43; // x10
  __int64 v44; // x11
  __int64 v45; // t1
  unsigned __int64 v46; // x8
  unsigned __int64 v47; // x8
  unsigned __int64 v48; // x0
  unsigned __int64 v49; // x27
  unsigned __int64 v50; // x24
  __int64 v51; // x28
  unsigned __int64 v52; // x3
  unsigned __int64 v53; // x9
  char *v54; // x8
  int v55; // t1
  char *v56; // x10
  __int64 v57; // x19
  _OWORD *v58; // x0
  __int64 v59; // x8
  unsigned __int64 v60; // x9
  __int64 v61; // x9
  unsigned __int64 v62; // x8
  _OWORD *v63; // x9
  __int128 *v64; // x10
  __int128 v65; // t1
  __int64 v66; // x8
  __int64 v67; // x19
  char *v68; // x8
  char *v69; // x10
  unsigned __int64 v70; // x3
  __int64 v71; // x11
  unsigned __int16 *v72; // x9
  __int64 v73; // x12
  __int64 v74; // t1
  __int64 v75; // x13
  __int64 v76; // t1
  unsigned __int64 v77; // x20
  _OWORD *v78; // x0
  __int64 v79; // x8
  unsigned __int64 v80; // x10
  unsigned __int64 v81; // x10
  unsigned int v82; // w9
  unsigned int v83; // w8
  bool v84; // cc
  unsigned int v86; // [xsp+4h] [xbp-CCh]
  unsigned int v87; // [xsp+8h] [xbp-C8h]
  unsigned int v88; // [xsp+Ch] [xbp-C4h]
  unsigned __int64 v90; // [xsp+18h] [xbp-B8h]
  unsigned int v92; // [xsp+2Ch] [xbp-A4h]
  unsigned __int64 v93; // [xsp+38h] [xbp-98h]
  unsigned __int64 v94; // [xsp+40h] [xbp-90h]
  unsigned __int64 v95; // [xsp+48h] [xbp-88h]
  unsigned __int64 v96; // [xsp+50h] [xbp-80h]
  unsigned int v98; // [xsp+64h] [xbp-6Ch]
  unsigned __int64 v99; // [xsp+68h] [xbp-68h]
  unsigned __int64 v100; // [xsp+70h] [xbp-60h]
  __int64 v101; // [xsp+78h] [xbp-58h] BYREF

  v5 = a4;
  v6 = (unsigned __int64)&a4[a5];
  v7 = (unsigned __int64)&a4[a5 - 8];
  v8 = *(_QWORD *)(a1 + 8);
  v9 = *(unsigned int *)(a1 + 24);
  v10 = *(_DWORD *)(a1 + 272);
  if ( v10 >= 6 )
    v10 = 6;
  if ( v10 <= 4 )
    v10 = 4;
  v98 = v10;
  v11 = *a3;
  v90 = v8 + v9;
  if ( (_DWORD)a4 == (_DWORD)v8 + (_DWORD)v9 )
    v12 = a4 + 1;
  else
    v12 = a4;
  v13 = (_DWORD)v12 - v8;
  v14 = 1 << *(_DWORD *)(a1 + 256);
  if ( v13 - (int)v9 > v14 && *(_DWORD *)(a1 + 40) == 0 )
    LODWORD(v9) = v13 - v14;
  v16 = v13 - v9;
  v86 = v16;
  v87 = a3[1];
  if ( v87 <= v16 )
    LODWORD(v17) = a3[1];
  else
    LODWORD(v17) = 0;
  v88 = *a3;
  if ( v11 <= v16 )
    v18 = v11;
  else
    v18 = 0;
  *(_DWORD *)(a1 + 300) = 0;
  if ( (unsigned __int64)v12 >= v7 )
    goto LABEL_155;
  v19 = a1;
  v20 = v6 - 7;
  v95 = v6 - 1;
  v96 = v6 - 3;
  v99 = v6 - 32;
  v100 = v6 - 7;
  v93 = (unsigned __int64)&a4[a5 - 8];
  v94 = (unsigned __int64)&a4[a5];
  do
  {
    v92 = v17;
    v21 = 0;
    if ( (_DWORD)v18 && *(_DWORD *)&v12[-(unsigned int)v18 + 1] == *(_DWORD *)(v12 + 1) )
    {
      v22 = v12 + 5;
      v23 = &v12[-(unsigned int)v18 + 5];
      if ( v20 <= (unsigned __int64)(v12 + 5) )
      {
        v25 = (unsigned __int16 *)(v12 + 5);
      }
      else
      {
        if ( *(_QWORD *)v23 != *(_QWORD *)v22 )
        {
          v30 = __clz(__rbit64(*(_QWORD *)v22 ^ *(_QWORD *)v23)) >> 3;
LABEL_41:
          v21 = v30 + 4;
          goto LABEL_42;
        }
        v24 = 0;
        v25 = (unsigned __int16 *)(v12 + 13);
        v23 = &v12[-(unsigned int)v18 + 13];
        while ( (unsigned __int64)v25 < v20 )
        {
          v27 = *(_QWORD *)v23;
          v23 += 8;
          v26 = v27;
          v29 = *(_QWORD *)v25;
          v25 += 4;
          v28 = v29;
          v24 += 8;
          if ( v26 != v29 )
          {
            v30 = v24 + (__clz(__rbit64(v28 ^ v26)) >> 3);
            goto LABEL_41;
          }
        }
      }
      if ( (unsigned __int64)v25 < v96 && *(_DWORD *)v23 == *(_DWORD *)v25 )
      {
        v23 += 4;
        v25 += 2;
      }
      if ( (unsigned __int64)v25 < v95 && *(unsigned __int16 *)v23 == *v25 )
      {
        v23 += 2;
        ++v25;
      }
      if ( (unsigned __int64)v25 < v6 && *v23 == *(_BYTE *)v25 )
        v25 = (unsigned __int16 *)((char *)v25 + 1);
      v30 = (char *)v25 - v22;
      goto LABEL_41;
    }
LABEL_42:
    v101 = 999999999;
    if ( v98 == 6 )
    {
      v31 = sub_1005034E8(v19, v12, v6, &v101);
    }
    else if ( v98 == 5 )
    {
      v31 = sub_10050329C(v19, v12, v6, &v101);
    }
    else
    {
      v31 = sub_100503054(v19, v12, v6, &v101);
    }
    if ( v31 <= v21 )
      v32 = v21;
    else
      v32 = v31;
    if ( v32 < 4 )
    {
      v33 = v12 - v5;
      v12 += ((unsigned __int64)(v12 - v5) >> 8) + 1;
      *(_DWORD *)(v19 + 300) = v33 > 0x7FF;
      v20 = v100;
      continue;
    }
    v20 = v100;
    if ( v31 <= v21 )
      v34 = 1;
    else
      v34 = v101;
    if ( v31 <= v21 )
      v35 = v12 + 1;
    else
      v35 = v12;
    if ( (unsigned __int64)v12 >= v7 )
    {
      v37 = v35;
      v50 = v34;
      v49 = v32;
      goto LABEL_95;
    }
    v36 = (unsigned __int16 *)(v12 + 13);
    while ( 1 )
    {
      v37 = v12 + 1;
      if ( !v34 )
      {
        v38 = v94;
        goto LABEL_84;
      }
      v38 = v94;
      if ( !(_DWORD)v18 || *(_DWORD *)v37 != *(_DWORD *)&v37[-(unsigned int)v18] )
        goto LABEL_84;
      v39 = v12 + 5;
      v40 = &v12[-(unsigned int)v18 + 5];
      if ( v20 <= (unsigned __int64)(v12 + 5) )
      {
        v42 = (unsigned __int16 *)(v12 + 5);
      }
      else
      {
        v41 = *(_QWORD *)v40;
        v42 = v36;
        if ( v41 != *(_QWORD *)v39 )
        {
          v46 = __clz(__rbit64(*(_QWORD *)v39 ^ v41)) >> 3;
LABEL_82:
          v47 = v46 + 4;
          if ( 3 * (int)v47 > (int)(3 * v32 + __clz(v34) - 30) )
          {
            v35 = v12 + 1;
            v34 = 1;
            v32 = v47;
          }
          goto LABEL_84;
        }
        while ( (unsigned __int64)v42 < v20 )
        {
          v43 = *(_QWORD *)((char *)v42 - (unsigned int)v18);
          v45 = *(_QWORD *)v42;
          v42 += 4;
          v44 = v45;
          if ( v43 != v45 )
          {
            v42 = (unsigned __int16 *)((char *)v42 + (__clz(__rbit64(v44 ^ v43)) >> 3) - 8);
            goto LABEL_81;
          }
        }
        v40 = (char *)v42 - (unsigned int)v18;
      }
      if ( (unsigned __int64)v42 < v96 && *(_DWORD *)v40 == *(_DWORD *)v42 )
      {
        v42 += 2;
        v40 += 4;
      }
      if ( (unsigned __int64)v42 < v95 && *(unsigned __int16 *)v40 == *v42 )
      {
        ++v42;
        v40 += 2;
      }
      if ( (unsigned __int64)v42 < v94 && *v40 == *(_BYTE *)v42 )
        v42 = (unsigned __int16 *)((char *)v42 + 1);
LABEL_81:
      v46 = (char *)v42 - v39;
      if ( v46 <= 0xFFFFFFFFFFFFFFFBLL )
        goto LABEL_82;
LABEL_84:
      v101 = 999999999;
      if ( v98 == 6 )
        v48 = sub_1005034E8(a1, v12 + 1, v38, &v101);
      else
        v48 = v98 == 5 ? sub_10050329C(a1, v12 + 1, v38, &v101) : sub_100503054(a1, v12 + 1, v38, &v101);
      v49 = v48;
      if ( v48 < 4 )
        break;
      v50 = v101;
      if ( (int)(__clz(v101) + 4 * v48 - 31) <= (int)(__clz(v34) + 4 * v32 - 27) )
        break;
      v36 = (unsigned __int16 *)((char *)v36 + 1);
      ++v12;
      v32 = v48;
      v34 = v101;
      v35 = v37;
      v20 = v100;
      if ( (unsigned __int64)v37 >= v93 )
        goto LABEL_95;
    }
    v37 = v35;
    v50 = v34;
    v49 = v32;
    v20 = v100;
LABEL_95:
    if ( v50 <= 3 )
    {
      v51 = a2;
      v52 = v99;
      v17 = v92;
    }
    else
    {
      v51 = a2;
      v52 = v99;
      if ( v37 > v5 && (unsigned __int64)&v37[-v50 + 3] > v90 )
      {
        v53 = 2 - v50;
        v54 = v37;
        while ( 1 )
        {
          v55 = (unsigned __int8)*--v54;
          if ( v55 != (unsigned __int8)v37[v53] )
            break;
          ++v49;
          if ( v54 > v5 )
          {
            v56 = &v37[v53];
            v37 = v54;
            if ( (unsigned __int64)v56 > v90 )
              continue;
          }
          goto LABEL_105;
        }
      }
      v54 = v37;
LABEL_105:
      v17 = v18;
      v18 = (unsigned int)(v50 - 3);
      v37 = v54;
    }
    v57 = v37 - v5;
    v58 = *(_OWORD **)(v51 + 24);
    if ( (unsigned __int64)v37 > v52 )
    {
      sub_1004DD840(v58, v5, v37);
      v20 = v100;
      goto LABEL_108;
    }
    *v58 = *(_OWORD *)v5;
    v61 = *(_QWORD *)(v51 + 24);
    if ( (unsigned __int64)v57 <= 0x10 )
    {
      *(_QWORD *)(v51 + 24) = v61 + v57;
      v59 = *(_QWORD *)(v51 + 8);
    }
    else
    {
      *(_OWORD *)(v61 + 16) = *((_OWORD *)v5 + 1);
      if ( v57 >= 33 )
      {
        v62 = v61 + v57;
        v63 = (_OWORD *)(v61 + 32);
        v64 = (__int128 *)(v5 + 48);
        do
        {
          *v63 = *(v64 - 1);
          v65 = *v64;
          v64 += 2;
          v63[1] = v65;
          v63 += 2;
        }
        while ( (unsigned __int64)v63 < v62 );
      }
LABEL_108:
      *(_QWORD *)(v51 + 24) += v57;
      v59 = *(_QWORD *)(v51 + 8);
      if ( (unsigned __int64)v57 >= 0x10000 )
      {
        v60 = (unsigned __int64)(v59 - *(_QWORD *)v51) >> 3;
        *(_DWORD *)(v51 + 72) = 1;
        *(_DWORD *)(v51 + 76) = v60;
      }
    }
    *(_WORD *)(v59 + 4) = v57;
    *(_DWORD *)v59 = v50;
    if ( v49 - 3 >= 0x10000 )
    {
      v81 = (unsigned __int64)(v59 - *(_QWORD *)v51) >> 3;
      *(_DWORD *)(v51 + 72) = 2;
      *(_DWORD *)(v51 + 76) = v81;
    }
    *(_WORD *)(v59 + 6) = v49 - 3;
    *(_QWORD *)(v51 + 8) = v59 + 8;
    v6 = v94;
    if ( *(_DWORD *)(a1 + 300) )
      *(_DWORD *)(a1 + 300) = 0;
    v5 = &v37[v49];
    if ( !(_DWORD)v17 )
    {
      v12 = &v37[v49];
      v19 = a1;
      v7 = v93;
      continue;
    }
    v7 = v93;
    v19 = a1;
    if ( (unsigned __int64)v5 > v93 )
      goto LABEL_153;
    v66 = v18;
    v67 = v17;
LABEL_123:
    v18 = v67;
    v67 = v66;
    if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v18] )
    {
      LODWORD(v17) = v18;
      v18 = v66;
      goto LABEL_153;
    }
    v68 = v5 + 4;
    v69 = &v5[-(unsigned int)v18 + 4];
    if ( v20 <= (unsigned __int64)(v5 + 4) )
    {
      v72 = (unsigned __int16 *)(v5 + 4);
      v70 = v99;
      goto LABEL_131;
    }
    v70 = v99;
    if ( *(_QWORD *)v69 == *(_QWORD *)v68 )
    {
      v71 = 0;
      v72 = (unsigned __int16 *)(v5 + 12);
      v69 = &v5[-(unsigned int)v18 + 12];
      while ( (unsigned __int64)v72 < v20 )
      {
        v74 = *(_QWORD *)v69;
        v69 += 8;
        v73 = v74;
        v76 = *(_QWORD *)v72;
        v72 += 4;
        v75 = v76;
        v71 += 8;
        if ( v73 != v76 )
        {
          v77 = v71 + (__clz(__rbit64(v75 ^ v73)) >> 3);
          goto LABEL_142;
        }
      }
LABEL_131:
      if ( (unsigned __int64)v72 < v96 && *(_DWORD *)v69 == *(_DWORD *)v72 )
      {
        v69 += 4;
        v72 += 2;
      }
      if ( (unsigned __int64)v72 < v95 && *(unsigned __int16 *)v69 == *v72 )
      {
        v69 += 2;
        ++v72;
      }
      if ( (unsigned __int64)v72 < v94 && *v69 == *(_BYTE *)v72 )
        v72 = (unsigned __int16 *)((char *)v72 + 1);
      v77 = (char *)v72 - v68;
    }
    else
    {
      v77 = __clz(__rbit64(*(_QWORD *)v68 ^ *(_QWORD *)v69)) >> 3;
    }
LABEL_142:
    v78 = *(_OWORD **)(v51 + 24);
    if ( (unsigned __int64)v5 <= v70 )
    {
      *v78 = *(_OWORD *)v5;
    }
    else
    {
      sub_1004DD840(v78, v5, v5);
      v20 = v100;
    }
    v79 = *(_QWORD *)(v51 + 8);
    *(_WORD *)(v79 + 4) = 0;
    *(_DWORD *)v79 = 1;
    if ( v77 + 1 >= 0x10000 )
    {
      v80 = (unsigned __int64)(v79 - *(_QWORD *)v51) >> 3;
      *(_DWORD *)(v51 + 72) = 2;
      *(_DWORD *)(v51 + 76) = v80;
    }
    *(_WORD *)(v79 + 6) = v77 + 1;
    *(_QWORD *)(v51 + 8) = v79 + 8;
    v5 += v77 + 4;
    if ( (_DWORD)v67 )
    {
      v66 = v18;
      LODWORD(v17) = v67;
      v12 = v5;
      if ( (unsigned __int64)v5 > v93 )
        continue;
      goto LABEL_123;
    }
    LODWORD(v17) = 0;
LABEL_153:
    v12 = v5;
  }
  while ( (unsigned __int64)v12 < v7 );
LABEL_155:
  v82 = v87;
  if ( v88 <= v86 )
    v83 = 0;
  else
    v83 = v88;
  if ( v87 <= v86 )
    v82 = 0;
  if ( (_DWORD)v18 )
  {
    v83 = v18;
    v84 = v88 > v86;
  }
  else
  {
    v84 = 0;
  }
  if ( v84 )
    v82 = v88;
  if ( (_DWORD)v17 )
    v82 = v17;
  *a3 = v83;
  a3[1] = v82;
  return v6 - (_QWORD)v5;
}
