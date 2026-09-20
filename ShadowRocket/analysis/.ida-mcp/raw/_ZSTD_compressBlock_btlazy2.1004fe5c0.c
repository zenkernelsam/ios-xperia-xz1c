// _ZSTD_compressBlock_btlazy2 @ 0x1004fe5c0
unsigned __int64 __fastcall ZSTD_compressBlock_btlazy2(__int64 a1, __int64 a2, unsigned int *a3, char *a4, __int64 a5)
{
  char *v5; // x23
  unsigned __int64 v6; // x25
  __int64 v7; // x8
  __int64 v8; // x9
  unsigned __int64 v9; // x16
  unsigned int v10; // w10
  unsigned int v11; // w13
  unsigned int v12; // w14
  char *v13; // x26
  int v14; // w8
  unsigned int v15; // w10
  unsigned int v17; // w10
  __int64 v18; // x20
  __int64 v19; // x24
  __int64 v20; // x27
  unsigned __int64 v21; // x22
  unsigned __int64 v22; // x21
  char *v23; // x19
  char *v24; // x8
  char *v25; // x10
  __int64 v26; // x11
  _DWORD *v27; // x9
  __int64 v28; // x12
  __int64 v29; // t1
  __int64 v30; // x13
  __int64 v31; // t1
  unsigned __int64 v32; // x8
  unsigned __int64 v33; // x0
  unsigned __int64 v34; // x20
  unsigned __int64 v35; // x8
  __int64 v36; // x28
  char *v37; // x25
  unsigned __int64 v38; // x21
  unsigned __int64 v39; // x27
  __int64 v40; // x0
  unsigned __int64 v41; // x2
  char *v42; // x8
  char *v43; // x10
  unsigned __int16 *v44; // x9
  __int64 v45; // x11
  __int64 v46; // t1
  __int64 v47; // x12
  __int64 v48; // t1
  unsigned __int64 v49; // x8
  unsigned __int64 v50; // x8
  char *v51; // x1
  unsigned __int64 v52; // x0
  __int64 v53; // x0
  unsigned __int64 v54; // x2
  char *v55; // x8
  char *v56; // x10
  _DWORD *v57; // x9
  __int64 v58; // x11
  __int64 v59; // t1
  __int64 v60; // x12
  __int64 v61; // t1
  unsigned __int64 v62; // x8
  unsigned __int64 v63; // x8
  char *v64; // x1
  unsigned __int64 v65; // x0
  __int64 v66; // x28
  unsigned __int64 v67; // x3
  unsigned __int64 v68; // x9
  char *v69; // x8
  int v70; // t1
  char *v71; // x10
  __int64 v72; // x19
  _OWORD *v73; // x0
  __int64 v74; // x8
  unsigned __int64 v75; // x9
  __int64 v76; // x9
  unsigned __int64 v77; // x8
  _OWORD *v78; // x9
  __int128 *v79; // x10
  __int128 v80; // t1
  __int64 v81; // x8
  __int64 v82; // x19
  char *v83; // x8
  char *v84; // x10
  unsigned __int64 v85; // x3
  __int64 v86; // x11
  unsigned __int16 *v87; // x9
  __int64 v88; // x12
  __int64 v89; // t1
  __int64 v90; // x13
  __int64 v91; // t1
  unsigned __int64 v92; // x20
  _OWORD *v93; // x0
  __int64 v94; // x8
  unsigned __int64 v95; // x10
  unsigned __int64 v96; // x10
  unsigned int v97; // w8
  unsigned int v98; // w9
  bool v99; // cc
  unsigned int v101; // [xsp+Ch] [xbp-C4h]
  unsigned int v102; // [xsp+10h] [xbp-C0h]
  unsigned int v103; // [xsp+14h] [xbp-BCh]
  unsigned int *v104; // [xsp+18h] [xbp-B8h]
  unsigned __int64 v105; // [xsp+20h] [xbp-B0h]
  unsigned int v107; // [xsp+34h] [xbp-9Ch]
  unsigned __int64 v108; // [xsp+40h] [xbp-90h]
  unsigned __int64 v109; // [xsp+48h] [xbp-88h]
  unsigned __int64 v110; // [xsp+50h] [xbp-80h]
  unsigned __int64 v111; // [xsp+58h] [xbp-78h]
  unsigned int v113; // [xsp+6Ch] [xbp-64h]
  unsigned __int64 v114; // [xsp+70h] [xbp-60h]
  __int64 v115; // [xsp+78h] [xbp-58h] BYREF

  v5 = a4;
  v6 = (unsigned __int64)&a4[a5];
  v7 = *(_QWORD *)(a1 + 8);
  v8 = *(unsigned int *)(a1 + 24);
  v9 = v7 + v8;
  v10 = *(_DWORD *)(a1 + 272);
  if ( v10 >= 6 )
    v10 = 6;
  if ( v10 <= 4 )
    v10 = 4;
  v113 = v10;
  v11 = *a3;
  v12 = a3[1];
  if ( (_DWORD)a4 == (_DWORD)v9 )
    v13 = a4 + 1;
  else
    v13 = a4;
  v14 = (_DWORD)v13 - v7;
  v15 = 1 << *(_DWORD *)(a1 + 256);
  if ( v14 - (int)v8 > v15 && *(_DWORD *)(a1 + 40) == 0 )
    LODWORD(v8) = v14 - v15;
  v17 = v14 - v8;
  if ( v12 <= v14 - (int)v8 )
    LODWORD(v18) = a3[1];
  else
    LODWORD(v18) = 0;
  if ( v11 <= v17 )
    v19 = v11;
  else
    v19 = 0;
  *(_DWORD *)(a1 + 300) = 0;
  v114 = (unsigned __int64)&a4[a5 - 8];
  if ( (unsigned __int64)v13 < v114 )
  {
    v20 = a1;
    v101 = v14 - v8;
    v102 = v12;
    v104 = a3;
    v105 = v9;
    v103 = v11;
    v21 = v6 - 7;
    v108 = v6 - 1;
    v109 = v6 - 3;
    v110 = v6 - 32;
    v111 = (unsigned __int64)&a4[a5];
    while ( 1 )
    {
      v22 = 0;
      v23 = v13 + 1;
      if ( (_DWORD)v19 && *(_DWORD *)&v23[-(unsigned int)v19] == *(_DWORD *)(v13 + 1) )
      {
        v24 = v13 + 5;
        v25 = &v13[-(unsigned int)v19 + 5];
        if ( v21 <= (unsigned __int64)(v13 + 5) )
        {
          v27 = v13 + 5;
LABEL_30:
          if ( (unsigned __int64)v27 < v109 && *(_DWORD *)v25 == *v27 )
          {
            v25 += 4;
            ++v27;
          }
          if ( (unsigned __int64)v27 < v108 && *(unsigned __int16 *)v25 == *(unsigned __int16 *)v27 )
          {
            v25 += 2;
            v27 = (_DWORD *)((char *)v27 + 2);
          }
          if ( (unsigned __int64)v27 < v6 && *v25 == *(_BYTE *)v27 )
            v27 = (_DWORD *)((char *)v27 + 1);
          v32 = (char *)v27 - v24;
        }
        else if ( *(_QWORD *)v25 == *(_QWORD *)v24 )
        {
          v26 = 0;
          v27 = v13 + 13;
          v25 = &v13[-(unsigned int)v19 + 13];
          do
          {
            if ( (unsigned __int64)v27 >= v21 )
              goto LABEL_30;
            v29 = *(_QWORD *)v25;
            v25 += 8;
            v28 = v29;
            v31 = *(_QWORD *)v27;
            v27 += 2;
            v30 = v31;
            v26 += 8;
          }
          while ( v28 == v31 );
          v32 = v26 + (__clz(__rbit64(v30 ^ v28)) >> 3);
        }
        else
        {
          v32 = __clz(__rbit64(*(_QWORD *)v24 ^ *(_QWORD *)v25)) >> 3;
        }
        v22 = v32 + 4;
      }
      v115 = 999999999;
      v107 = v18;
      if ( v113 == 6 )
      {
        v33 = sub_10050380C(v20, v13, v6, &v115);
      }
      else if ( v113 == 5 )
      {
        v33 = sub_1005037A0(v20, v13, v6, &v115);
      }
      else
      {
        v33 = sub_100503734(v20, v13, v6, &v115);
      }
      if ( v33 <= v22 )
        v34 = v22;
      else
        v34 = v33;
      if ( v34 < 4 )
      {
        v35 = v13 - v5;
        v13 += ((unsigned __int64)(v13 - v5) >> 8) + 1;
        *(_DWORD *)(v20 + 300) = v35 > 0x7FF;
        LODWORD(v18) = v107;
        goto LABEL_185;
      }
      if ( v33 <= v22 )
        v36 = 1;
      else
        v36 = v115;
      if ( v33 > v22 )
        v23 = v13;
      v37 = v23;
      v38 = v36;
      v39 = v34;
      if ( (unsigned __int64)v13 < v114 )
      {
        while ( 1 )
        {
          v37 = v13 + 1;
          if ( !v36 )
          {
            v41 = v111;
            v40 = a1;
            goto LABEL_83;
          }
          v41 = v111;
          v40 = a1;
          if ( !(_DWORD)v19 || *(_DWORD *)v37 != *(_DWORD *)&v37[-(unsigned int)v19] )
            goto LABEL_83;
          v42 = v13 + 5;
          v43 = &v13[-(unsigned int)v19 + 5];
          if ( v21 <= (unsigned __int64)(v13 + 5) )
            break;
          if ( *(_QWORD *)v43 == *(_QWORD *)v42 )
          {
            v44 = (unsigned __int16 *)(v13 + 13);
            v43 = &v13[-(unsigned int)v19 + 13];
            do
            {
              if ( (unsigned __int64)v44 >= v21 )
                goto LABEL_69;
              v46 = *(_QWORD *)v43;
              v43 += 8;
              v45 = v46;
              v48 = *(_QWORD *)v44;
              v44 += 4;
              v47 = v48;
            }
            while ( v45 == v48 );
            v44 = (unsigned __int16 *)((char *)v44 + (__clz(__rbit64(v47 ^ v45)) >> 3) - 8);
LABEL_78:
            v49 = (char *)v44 - v42;
            if ( v49 > 0xFFFFFFFFFFFFFFFBLL )
              goto LABEL_83;
            goto LABEL_81;
          }
          v49 = __clz(__rbit64(*(_QWORD *)v42 ^ *(_QWORD *)v43)) >> 3;
LABEL_81:
          v50 = v49 + 4;
          if ( 3 * (int)v50 > (int)(3 * v34 + __clz(v36) - 30) )
          {
            v23 = v13 + 1;
            v36 = 1;
            v34 = v50;
          }
LABEL_83:
          v115 = 999999999;
          v51 = v13 + 1;
          if ( v113 == 6 )
          {
            v52 = sub_10050380C(v40, v51, v41, &v115);
          }
          else if ( v113 == 5 )
          {
            v52 = sub_1005037A0(v40, v51, v41, &v115);
          }
          else
          {
            v52 = sub_100503734(v40, v51, v41, &v115);
          }
          v39 = v52;
          if ( v52 >= 4 )
          {
            v38 = v115;
            if ( (int)(__clz(v115) + 4 * v52 - 31) > (int)(__clz(v36) + 4 * v34 - 27) )
              goto LABEL_123;
          }
          if ( (unsigned __int64)v37 >= v114 )
            goto LABEL_125;
          v37 = v13 + 2;
          if ( !v36 )
          {
            v54 = v111;
            v53 = a1;
            goto LABEL_116;
          }
          v54 = v111;
          v53 = a1;
          if ( !(_DWORD)v19 || *(_DWORD *)v37 != *(_DWORD *)&v37[-(unsigned int)v19] )
            goto LABEL_116;
          v55 = v13 + 6;
          v56 = &v13[-(unsigned int)v19 + 6];
          if ( v21 <= (unsigned __int64)(v13 + 6) )
          {
            v57 = v13 + 6;
LABEL_102:
            if ( (unsigned __int64)v57 < v109 && *(_DWORD *)v56 == *v57 )
            {
              ++v57;
              v56 += 4;
            }
            if ( (unsigned __int64)v57 < v108 && *(unsigned __int16 *)v56 == *(unsigned __int16 *)v57 )
            {
              v57 = (_DWORD *)((char *)v57 + 2);
              v56 += 2;
            }
            if ( (unsigned __int64)v57 < v111 && *v56 == *(_BYTE *)v57 )
              v57 = (_DWORD *)((char *)v57 + 1);
            goto LABEL_111;
          }
          if ( *(_QWORD *)v56 == *(_QWORD *)v55 )
          {
            v57 = v13 + 14;
            v56 = &v13[-(unsigned int)v19 + 14];
            do
            {
              if ( (unsigned __int64)v57 >= v21 )
                goto LABEL_102;
              v59 = *(_QWORD *)v56;
              v56 += 8;
              v58 = v59;
              v61 = *(_QWORD *)v57;
              v57 += 2;
              v60 = v61;
            }
            while ( v58 == v61 );
            v57 = (_DWORD *)((char *)v57 + (__clz(__rbit64(v60 ^ v58)) >> 3) - 8);
LABEL_111:
            v62 = (char *)v57 - v55;
            if ( v62 > 0xFFFFFFFFFFFFFFFBLL )
              goto LABEL_116;
            goto LABEL_114;
          }
          v62 = __clz(__rbit64(*(_QWORD *)v55 ^ *(_QWORD *)v56)) >> 3;
LABEL_114:
          v63 = v62 + 4;
          if ( (int)(__clz(v36) + 4 * v34 - 30) < 4 * (int)v63 )
          {
            v23 = v13 + 2;
            v36 = 1;
            v34 = v63;
          }
LABEL_116:
          v115 = 999999999;
          v64 = v13 + 2;
          if ( v113 == 6 )
          {
            v65 = sub_10050380C(v53, v64, v54, &v115);
          }
          else if ( v113 == 5 )
          {
            v65 = sub_1005037A0(v53, v64, v54, &v115);
          }
          else
          {
            v65 = sub_100503734(v53, v64, v54, &v115);
          }
          v39 = v65;
          if ( v65 < 4 || (v38 = v115, (int)(__clz(v115) + 4 * v65 - 31) <= (int)(__clz(v36) + 4 * v34 - 24)) )
          {
LABEL_125:
            v37 = v23;
            v38 = v36;
            v39 = v34;
            goto LABEL_126;
          }
LABEL_123:
          v13 = v37;
          v34 = v39;
          v36 = v38;
          v23 = v37;
          if ( (unsigned __int64)v37 >= v114 )
            goto LABEL_126;
        }
        v44 = (unsigned __int16 *)(v13 + 5);
LABEL_69:
        if ( (unsigned __int64)v44 < v109 && *(_DWORD *)v43 == *(_DWORD *)v44 )
        {
          v43 += 4;
          v44 += 2;
        }
        if ( (unsigned __int64)v44 < v108 && *(unsigned __int16 *)v43 == *v44 )
        {
          v43 += 2;
          ++v44;
        }
        if ( (unsigned __int64)v44 < v111 && *v43 == *(_BYTE *)v44 )
          v44 = (unsigned __int16 *)((char *)v44 + 1);
        goto LABEL_78;
      }
LABEL_126:
      v18 = v107;
      if ( v38 <= 3 )
      {
        v66 = a2;
        v67 = v110;
      }
      else
      {
        v66 = a2;
        v67 = v110;
        if ( v37 > v5 && (unsigned __int64)&v37[-v38 + 3] > v105 )
        {
          v68 = 2 - v38;
          v69 = v37;
          while ( 1 )
          {
            v70 = (unsigned __int8)*--v69;
            if ( v70 != (unsigned __int8)v37[v68] )
              break;
            ++v39;
            if ( v69 > v5 )
            {
              v71 = &v37[v68];
              v37 = v69;
              if ( (unsigned __int64)v71 > v105 )
                continue;
            }
            goto LABEL_136;
          }
        }
        v69 = v37;
LABEL_136:
        v18 = v19;
        v19 = (unsigned int)(v38 - 3);
        v37 = v69;
      }
      v72 = v37 - v5;
      v73 = *(_OWORD **)(v66 + 24);
      if ( (unsigned __int64)v37 > v67 )
        break;
      *v73 = *(_OWORD *)v5;
      v76 = *(_QWORD *)(v66 + 24);
      if ( (unsigned __int64)v72 > 0x10 )
      {
        *(_OWORD *)(v76 + 16) = *((_OWORD *)v5 + 1);
        if ( v72 >= 33 )
        {
          v77 = v76 + v72;
          v78 = (_OWORD *)(v76 + 32);
          v79 = (__int128 *)(v5 + 48);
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
        goto LABEL_139;
      }
      *(_QWORD *)(v66 + 24) = v76 + v72;
      v74 = *(_QWORD *)(v66 + 8);
LABEL_147:
      *(_WORD *)(v74 + 4) = v72;
      *(_DWORD *)v74 = v38;
      if ( v39 - 3 >= 0x10000 )
      {
        v96 = (unsigned __int64)(v74 - *(_QWORD *)v66) >> 3;
        *(_DWORD *)(v66 + 72) = 2;
        *(_DWORD *)(v66 + 76) = v96;
      }
      *(_WORD *)(v74 + 6) = v39 - 3;
      *(_QWORD *)(v66 + 8) = v74 + 8;
      if ( *(_DWORD *)(a1 + 300) )
        *(_DWORD *)(a1 + 300) = 0;
      v5 = &v37[v39];
      if ( !(_DWORD)v18 )
      {
        v13 = &v37[v39];
        v6 = v111;
        v20 = a1;
        goto LABEL_185;
      }
      v6 = v111;
      v20 = a1;
      if ( (unsigned __int64)v5 > v114 )
        goto LABEL_184;
      v81 = v19;
      v82 = v18;
      while ( 1 )
      {
        v19 = v82;
        v82 = v81;
        if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v19] )
        {
          LODWORD(v18) = v19;
          v19 = v81;
          goto LABEL_184;
        }
        v83 = v5 + 4;
        v84 = &v5[-(unsigned int)v19 + 4];
        if ( v21 <= (unsigned __int64)(v5 + 4) )
        {
          v87 = (unsigned __int16 *)(v5 + 4);
          v85 = v110;
        }
        else
        {
          v85 = v110;
          if ( *(_QWORD *)v84 != *(_QWORD *)v83 )
          {
            v92 = __clz(__rbit64(*(_QWORD *)v83 ^ *(_QWORD *)v84)) >> 3;
            goto LABEL_173;
          }
          v86 = 0;
          v87 = (unsigned __int16 *)(v5 + 12);
          v84 = &v5[-(unsigned int)v19 + 12];
          while ( (unsigned __int64)v87 < v21 )
          {
            v89 = *(_QWORD *)v84;
            v84 += 8;
            v88 = v89;
            v91 = *(_QWORD *)v87;
            v87 += 4;
            v90 = v91;
            v86 += 8;
            if ( v88 != v91 )
            {
              v92 = v86 + (__clz(__rbit64(v90 ^ v88)) >> 3);
              goto LABEL_173;
            }
          }
        }
        if ( (unsigned __int64)v87 < v109 && *(_DWORD *)v84 == *(_DWORD *)v87 )
        {
          v84 += 4;
          v87 += 2;
        }
        if ( (unsigned __int64)v87 < v108 && *(unsigned __int16 *)v84 == *v87 )
        {
          v84 += 2;
          ++v87;
        }
        if ( (unsigned __int64)v87 < v111 && *v84 == *(_BYTE *)v87 )
          v87 = (unsigned __int16 *)((char *)v87 + 1);
        v92 = (char *)v87 - v83;
LABEL_173:
        v93 = *(_OWORD **)(v66 + 24);
        if ( (unsigned __int64)v5 <= v85 )
          *v93 = *(_OWORD *)v5;
        else
          sub_1004DD840(v93, v5, v5);
        v94 = *(_QWORD *)(v66 + 8);
        *(_WORD *)(v94 + 4) = 0;
        *(_DWORD *)v94 = 1;
        if ( v92 + 1 >= 0x10000 )
        {
          v95 = (unsigned __int64)(v94 - *(_QWORD *)v66) >> 3;
          *(_DWORD *)(v66 + 72) = 2;
          *(_DWORD *)(v66 + 76) = v95;
        }
        *(_WORD *)(v94 + 6) = v92 + 1;
        *(_QWORD *)(v66 + 8) = v94 + 8;
        v5 += v92 + 4;
        if ( !(_DWORD)v82 )
          break;
        v81 = v19;
        LODWORD(v18) = v82;
        v13 = v5;
        if ( (unsigned __int64)v5 > v114 )
          goto LABEL_185;
      }
      LODWORD(v18) = 0;
LABEL_184:
      v13 = v5;
LABEL_185:
      if ( (unsigned __int64)v13 >= v114 )
      {
        a3 = v104;
        v12 = v102;
        v11 = v103;
        v17 = v101;
        goto LABEL_187;
      }
    }
    sub_1004DD840(v73, v5, v37);
LABEL_139:
    *(_QWORD *)(v66 + 24) += v72;
    v74 = *(_QWORD *)(v66 + 8);
    if ( (unsigned __int64)v72 >= 0x10000 )
    {
      v75 = (unsigned __int64)(v74 - *(_QWORD *)v66) >> 3;
      *(_DWORD *)(v66 + 72) = 1;
      *(_DWORD *)(v66 + 76) = v75;
    }
    goto LABEL_147;
  }
LABEL_187:
  if ( v11 <= v17 )
    v97 = 0;
  else
    v97 = v11;
  if ( v12 <= v17 )
    v98 = 0;
  else
    v98 = v12;
  if ( (_DWORD)v19 )
  {
    v97 = v19;
    v99 = v11 > v17;
  }
  else
  {
    v99 = 0;
  }
  if ( v99 )
    v98 = v11;
  if ( (_DWORD)v18 )
    v98 = v18;
  *a3 = v97;
  a3[1] = v98;
  return v6 - (_QWORD)v5;
}
