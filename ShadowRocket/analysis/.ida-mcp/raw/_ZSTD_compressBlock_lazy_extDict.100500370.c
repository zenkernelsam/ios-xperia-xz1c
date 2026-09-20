// _ZSTD_compressBlock_lazy_extDict @ 0x100500370
__int64 __fastcall ZSTD_compressBlock_lazy_extDict(__int64 a1, __int64 a2, unsigned int *a3, _OWORD *a4, __int64 a5)
{
  _OWORD *v5; // x25
  char *v6; // x28
  unsigned __int64 v7; // x27
  __int64 v8; // x21
  __int64 v9; // x23
  __int64 v10; // x9
  __int64 v11; // x12
  int v12; // w8
  unsigned int v13; // w10
  __int64 v14; // x19
  _OWORD *v15; // x26
  __int64 v16; // x24
  int v18; // w10
  int v19; // w11
  __int64 v21; // x8
  __int64 v22; // x9
  bool v23; // cc
  _DWORD *v24; // x9
  char *v25; // x3
  unsigned __int64 v26; // x20
  unsigned __int64 v27; // x0
  unsigned __int64 v28; // x23
  unsigned __int64 v29; // x8
  bool v30; // cc
  unsigned __int64 v31; // x20
  unsigned __int64 v32; // x8
  unsigned __int64 v33; // x27
  char *v34; // x24
  __int64 v35; // x21
  _DWORD *v36; // x28
  int v38; // w11
  __int64 v39; // x8
  __int64 v40; // x9
  _DWORD *v42; // x9
  __int64 v43; // x3
  unsigned __int64 v44; // x0
  __int64 v45; // x1
  unsigned __int64 v46; // x0
  unsigned int v47; // w8
  __int64 v48; // x9
  unsigned int v49; // w10
  unsigned __int64 v50; // x8
  __int64 v51; // x11
  unsigned __int8 *v52; // x10
  unsigned __int8 *v53; // x9
  unsigned __int8 *v54; // x11
  __int64 v55; // x21
  _OWORD *v56; // x0
  __int64 v57; // x8
  unsigned __int64 v58; // x9
  __int64 v59; // x9
  unsigned __int64 v60; // x8
  _OWORD *v61; // x9
  __int128 *v62; // x10
  __int128 v63; // t1
  unsigned int v64; // w8
  __int64 v65; // x0
  __int64 v66; // x20
  int v67; // w10
  int v68; // w11
  __int64 v70; // x8
  __int64 v71; // x9
  _DWORD *v73; // x9
  char *v74; // x3
  __int64 v75; // x26
  _OWORD *v76; // x0
  __int64 v77; // x8
  unsigned __int64 v78; // x10
  unsigned __int64 v79; // x10
  int v82; // [xsp+Ch] [xbp-E4h]
  int v83; // [xsp+10h] [xbp-E0h]
  int v84; // [xsp+14h] [xbp-DCh]
  unsigned __int64 v85; // [xsp+18h] [xbp-D8h]
  int v87; // [xsp+38h] [xbp-B8h]
  __int64 v88; // [xsp+48h] [xbp-A8h]
  unsigned __int64 v89; // [xsp+50h] [xbp-A0h]
  unsigned __int64 v90; // [xsp+58h] [xbp-98h]
  unsigned int v91; // [xsp+64h] [xbp-8Ch]
  __int64 v92; // [xsp+68h] [xbp-88h]
  char *v93; // [xsp+70h] [xbp-80h]
  unsigned __int64 v94; // [xsp+78h] [xbp-78h]
  unsigned int v95; // [xsp+80h] [xbp-70h]
  unsigned int v96; // [xsp+84h] [xbp-6Ch]
  unsigned int v97; // [xsp+88h] [xbp-68h]
  unsigned int v98[4]; // [xsp+90h] [xbp-60h] BYREF

  v5 = a4;
  v6 = (char *)a4 + a5;
  v7 = (unsigned __int64)a4 + a5 - 8;
  v9 = *(_QWORD *)(a1 + 8);
  v8 = *(_QWORD *)(a1 + 16);
  v11 = *(unsigned int *)(a1 + 24);
  v10 = *(unsigned int *)(a1 + 28);
  v12 = *(_DWORD *)(a1 + 256);
  v13 = *(_DWORD *)(a1 + 272);
  if ( v13 >= 6 )
    v13 = 6;
  if ( v13 <= 4 )
    v13 = 4;
  v95 = v13;
  v14 = *a3;
  v91 = a3[1];
  *(_DWORD *)(a1 + 300) = 0;
  v94 = v9 + v11;
  if ( (_OWORD *)(v9 + v11) == a4 )
    v15 = (_OWORD *)((char *)a4 + 1);
  else
    v15 = a4;
  if ( (unsigned __int64)v15 < v7 )
  {
    v16 = a2;
    v93 = (char *)(v8 + v11);
    v85 = v8 + v10;
    v89 = (unsigned __int64)(v6 - 32);
    v96 = 1 << v12;
    v84 = 1 - v9 - (1 << v12);
    v83 = 1 - v9;
    v97 = v11;
    v82 = 1 - (v11 + v9);
    v88 = v9;
    v90 = (unsigned __int64)a4 + a5 - 8;
    v92 = v8;
    while ( 1 )
    {
      v18 = (_DWORD)v15 - v9 + 1;
      v19 = v18 - v96;
      if ( v18 - *(_DWORD *)(a1 + 28) <= v96 || *(_DWORD *)(a1 + 40) != 0 )
        v19 = *(_DWORD *)(a1 + 28);
      v21 = (unsigned int)(v18 - v14);
      if ( (unsigned int)v21 >= v97 )
        v22 = v9;
      else
        v22 = v8;
      v23 = (unsigned int)v14 > v18 - v19 || (unsigned int)v21 - v97 > 0xFFFFFFFC;
      if ( v23 || (v24 = (_DWORD *)(v22 + v21), *(_DWORD *)((char *)v15 + 1) != *v24) )
      {
        v26 = 0;
      }
      else
      {
        if ( (unsigned int)v21 >= v97 )
          v25 = v6;
        else
          v25 = v93;
        v26 = sub_1004ECFC8((char *)v15 + 5, v24 + 1, v6, v25, v94) + 4;
      }
      *(_QWORD *)v98 = 999999999;
      if ( v95 == 6 )
      {
        v27 = sub_100506E18(a1, v15, v6, v98);
      }
      else if ( v95 == 5 )
      {
        v27 = sub_100506B14(a1, v15, v6, v98);
      }
      else
      {
        v27 = sub_100506818(a1, v15, v6, v98);
      }
      if ( v27 <= v26 )
        v28 = v26;
      else
        v28 = v27;
      if ( v28 < 4 )
      {
        v29 = (char *)v15 - (char *)v5;
        v15 = (_OWORD *)((char *)v15 + ((unsigned __int64)((char *)v15 - (char *)v5) >> 8) + 1);
        *(_DWORD *)(a1 + 300) = v29 > 0x8FF;
        v9 = v88;
        v8 = v92;
        goto LABEL_106;
      }
      v30 = v27 > v26;
      if ( v27 <= v26 )
        v31 = 1;
      else
        v31 = *(_QWORD *)v98;
      v32 = v7;
      if ( v30 )
        v33 = (unsigned __int64)v15;
      else
        v33 = (unsigned __int64)v15 + 1;
      if ( (unsigned __int64)v15 < v32 )
      {
        v34 = v6;
        v35 = 0;
        v87 = v83 + (_DWORD)v15;
        while ( 1 )
        {
          v36 = (_DWORD *)((char *)v15 + v35 + 1);
          if ( v31 )
          {
            if ( v87 + (int)v35 - *(_DWORD *)(a1 + 28) > v96 && *(_DWORD *)(a1 + 40) == 0 )
              v38 = v84 + (_DWORD)v15 + v35;
            else
              v38 = *(_DWORD *)(a1 + 28);
            v39 = (unsigned int)(v83 + (_DWORD)v15 - v14 + v35);
            v40 = v88;
            if ( (unsigned int)v39 < v97 )
              v40 = v92;
            if ( (unsigned int)v14 <= v87 + (int)v35 - v38
              && (unsigned int)(v82 + (_DWORD)v15 - v14 + v35) <= 0xFFFFFFFC )
            {
              v42 = (_DWORD *)(v40 + v39);
              if ( *v36 == *v42 )
              {
                v43 = (__int64)((unsigned int)v39 >= v97 ? v34 : v93);
                v44 = sub_1004ECFC8((char *)v15 + v35 + 5, v42 + 1, v34, v43, v94);
                if ( v44 <= 0xFFFFFFFFFFFFFFFBLL && 3 * ((int)v44 + 4) > (int)(__clz(v31) + 3 * v28 - 30) )
                {
                  v33 = (unsigned __int64)v15 + v35 + 1;
                  v31 = 1;
                  v28 = v44 + 4;
                }
              }
            }
          }
          *(_QWORD *)v98 = 999999999;
          v45 = (__int64)v15 + v35 + 1;
          if ( v95 == 6 )
            v46 = sub_100506E18(a1, v45, v34, v98);
          else
            v46 = v95 == 5 ? sub_100506B14(a1, v45, v34, v98) : sub_100506818(a1, v45, v34, v98);
          if ( v46 < 4 || (int)(__clz(v98[0]) + 4 * v46 - 31) <= (int)(__clz(v31) + 4 * v28 - 27) )
            break;
          ++v35;
          v28 = v46;
          v31 = *(_QWORD *)v98;
          v33 = (unsigned __int64)v36;
          if ( (unsigned __int64)v15 + v35 >= v90 )
          {
            v33 = (unsigned __int64)v15 + v35;
            v31 = *(_QWORD *)v98;
            v28 = v46;
            break;
          }
        }
        v6 = v34;
        v16 = a2;
      }
      v47 = v91;
      if ( v31 > 3 )
      {
        v48 = v88;
        v49 = v33 - (v31 + v88) + 3;
        if ( v97 > v49 )
          v48 = v92;
        v50 = v94;
        if ( v97 > v49 )
          v50 = v85;
        if ( v33 > (unsigned __int64)v5 && v48 + (unsigned __int64)v49 > v50 )
        {
          v51 = v49;
          v52 = (unsigned __int8 *)(v33 - 1);
          v53 = (unsigned __int8 *)(v48 + v51 - 1);
          while ( *v52 == *v53 )
          {
            ++v28;
            v54 = v52 - 1;
            if ( v52 > (unsigned __int8 *)v5 )
            {
              --v52;
              v23 = (unsigned __int64)v53-- > v50;
              if ( v23 )
                continue;
            }
            v33 = (unsigned __int64)(v54 + 1);
            goto LABEL_89;
          }
          v33 = (unsigned __int64)(v52 + 1);
        }
LABEL_89:
        v47 = v14;
        v14 = (unsigned int)(v31 - 3);
      }
      v55 = v33 - (_QWORD)v5;
      v56 = *(_OWORD **)(v16 + 24);
      v91 = v47;
      if ( v33 > v89 )
        break;
      *v56 = *v5;
      v59 = *(_QWORD *)(v16 + 24);
      if ( (unsigned __int64)v55 > 0x10 )
      {
        *(_OWORD *)(v59 + 16) = v5[1];
        if ( v55 >= 33 )
        {
          v60 = v59 + v55;
          v61 = (_OWORD *)(v59 + 32);
          v62 = v5 + 3;
          do
          {
            *v61 = *(v62 - 1);
            v63 = *v62;
            v62 += 2;
            v61[1] = v63;
            v61 += 2;
          }
          while ( (unsigned __int64)v61 < v60 );
        }
        goto LABEL_92;
      }
      *(_QWORD *)(v16 + 24) = v59 + v55;
      v57 = *(_QWORD *)(v16 + 8);
LABEL_100:
      *(_WORD *)(v57 + 4) = v55;
      *(_DWORD *)v57 = v31;
      if ( v28 - 3 >= 0x10000 )
      {
        v79 = (unsigned __int64)(v57 - *(_QWORD *)v16) >> 3;
        *(_DWORD *)(v16 + 72) = 2;
        *(_DWORD *)(v16 + 76) = v79;
      }
      *(_WORD *)(v57 + 6) = v28 - 3;
      *(_QWORD *)(v16 + 8) = v57 + 8;
      v8 = v92;
      if ( *(_DWORD *)(a1 + 300) )
        *(_DWORD *)(a1 + 300) = 0;
      v5 = (_OWORD *)(v33 + v28);
      v7 = v90;
      if ( (unsigned __int64)v5 <= v90 )
      {
        v65 = v14;
        v66 = v91;
        v9 = v88;
        while ( 1 )
        {
          v14 = v66;
          v66 = v65;
          v67 = (_DWORD)v5 - v88;
          v68 = (_DWORD)v5 - v88 - v96;
          if ( (int)v5 - (int)v88 - *(_DWORD *)(a1 + 28) <= v96 || *(_DWORD *)(a1 + 40) != 0 )
            v68 = *(_DWORD *)(a1 + 28);
          v70 = (unsigned int)(v67 - v14);
          v71 = (unsigned int)v70 >= v97 ? v88 : v92;
          if ( (unsigned int)v14 > v67 - v68 || (unsigned int)v70 - v97 > 0xFFFFFFFC )
            break;
          v73 = (_DWORD *)(v71 + v70);
          if ( *(_DWORD *)v5 != *v73 )
            break;
          if ( (unsigned int)v70 >= v97 )
            v74 = v6;
          else
            v74 = v93;
          v75 = sub_1004ECFC8((char *)v5 + 4, v73 + 1, v6, v74, v94);
          v76 = *(_OWORD **)(v16 + 24);
          if ( (unsigned __int64)v5 <= v89 )
            *v76 = *v5;
          else
            sub_1004DD840(v76, v5, v5);
          v77 = *(_QWORD *)(v16 + 8);
          *(_WORD *)(v77 + 4) = 0;
          *(_DWORD *)v77 = 1;
          if ( (unsigned __int64)(v75 + 1) >= 0x10000 )
          {
            v78 = (unsigned __int64)(v77 - *(_QWORD *)v16) >> 3;
            *(_DWORD *)(v16 + 72) = 2;
            *(_DWORD *)(v16 + 76) = v78;
          }
          *(_WORD *)(v77 + 6) = v75 + 1;
          v5 = (_OWORD *)((char *)v5 + v75 + 4);
          *(_QWORD *)(v16 + 8) = v77 + 8;
          v65 = v14;
          v64 = v66;
          v15 = v5;
          if ( (unsigned __int64)v5 > v90 )
            goto LABEL_107;
        }
        v64 = v14;
        v14 = v65;
        v15 = v5;
        goto LABEL_107;
      }
      v15 = v5;
      v9 = v88;
LABEL_106:
      v64 = v91;
LABEL_107:
      v91 = v64;
      if ( (unsigned __int64)v15 >= v7 )
        goto LABEL_134;
    }
    sub_1004DD840(v56, v5, v33);
LABEL_92:
    *(_QWORD *)(v16 + 24) += v55;
    v57 = *(_QWORD *)(v16 + 8);
    if ( (unsigned __int64)v55 >= 0x10000 )
    {
      v58 = (unsigned __int64)(v57 - *(_QWORD *)v16) >> 3;
      *(_DWORD *)(v16 + 72) = 1;
      *(_DWORD *)(v16 + 76) = v58;
    }
    goto LABEL_100;
  }
LABEL_134:
  *a3 = v14;
  a3[1] = v91;
  return v6 - (char *)v5;
}
