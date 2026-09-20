// _BrotliEncoderCompressStream @ 0x100204af0
__int64 __fastcall BrotliEncoderCompressStream(
        __int64 a1,
        int a2,
        unsigned __int64 *a3,
        const void **a4,
        size_t *a5,
        void **a6,
        unsigned __int64 *a7)
{
  __int64 v14; // x8
  __int64 result; // x0
  unsigned __int64 v16; // x8
  int v17; // w9
  int v18; // w8
  __int64 v19; // x25
  __int64 v20; // x8
  unsigned __int64 v21; // x9
  unsigned __int64 v22; // x10
  __int64 v23; // x11
  unsigned __int64 v24; // x10
  unsigned __int64 v25; // x8
  size_t v26; // x8
  size_t v27; // x26
  size_t v28; // x26
  unsigned int v29; // w12
  unsigned __int64 v30; // x9
  unsigned int v31; // w9
  unsigned __int64 v32; // x28
  unsigned __int64 v33; // x10
  __int64 v34; // x26
  unsigned __int64 v35; // x23
  unsigned __int64 v36; // x26
  size_t v37; // x8
  size_t v38; // x26
  void **v39; // x23
  char *v40; // x27
  unsigned int v41; // w8
  _BYTE *v42; // x0
  _BYTE *v43; // x28
  const void *v44; // x1
  __int64 v45; // x8
  unsigned __int64 v46; // x8
  int v47; // w8
  unsigned __int64 v48; // x8
  _BOOL8 v49; // x26
  _BOOL8 v50; // x27
  __int64 v51; // x9
  unsigned __int64 v52; // x10
  unsigned __int64 v53; // x8
  int v54; // w8
  unsigned int v55; // w23
  _BYTE *v56; // x0
  _BYTE *v57; // x28
  const void *v58; // x1
  __int64 v59; // x8
  __int64 v60; // x9
  __int64 v61; // x23
  __int64 v62; // x8
  void *v63; // x0
  char *v64; // x1
  size_t v65; // x2
  int v66; // w8
  _DWORD *v67; // x8
  size_t v68; // x9
  size_t v69; // x2
  size_t v70; // x2
  __int64 v71; // x8
  __int64 v72; // x27
  int v73; // w8
  unsigned __int64 v74; // x23
  unsigned __int64 v75; // x27
  bool v76; // cc
  _BOOL4 v77; // w9
  int v78; // w8
  unsigned __int64 v79; // x26
  _BYTE *v80; // x28
  __int64 v81; // x8
  void *v82; // x1
  char v83; // w8
  unsigned __int64 v84; // x9
  unsigned __int64 v85; // x10
  __int64 v86; // [xsp+20h] [xbp-C0h]
  void *v87; // [xsp+28h] [xbp-B8h]
  void *__dst; // [xsp+40h] [xbp-A0h]
  int v89; // [xsp+4Ch] [xbp-94h]
  int v90[2]; // [xsp+50h] [xbp-90h]
  unsigned __int64 v91; // [xsp+60h] [xbp-80h]
  unsigned int v92; // [xsp+6Ch] [xbp-74h]
  size_t v93; // [xsp+70h] [xbp-70h]
  void **v94; // [xsp+78h] [xbp-68h]
  __int64 v95; // [xsp+80h] [xbp-60h] BYREF
  unsigned __int64 v96; // [xsp+88h] [xbp-58h] BYREF

  ((void (*)(void))sub_1002054C8)();
  v14 = *(unsigned int *)(a1 + 5440);
  if ( (_DWORD)v14 != -1 )
  {
    result = 0;
    if ( a2 != 3 || *a3 != v14 )
      return result;
LABEL_6:
    if ( !*(_QWORD *)(a1 + 16) )
    {
      v16 = *(_QWORD *)(a1 + 160) - *(_QWORD *)(a1 + 256);
      if ( v16 >= 0x40000000 )
        v16 = 0x40000000;
      *(_QWORD *)(a1 + 16) = v16;
    }
    if ( *a3 <= 0x1000000 )
    {
      v17 = *(_DWORD *)(a1 + 5444);
      if ( !v17 )
      {
        *(_DWORD *)(a1 + 5440) = *a3;
        *(_DWORD *)(a1 + 5444) = 3;
LABEL_19:
        v19 = a1 + 5424;
        while ( 1 )
        {
          while ( 1 )
          {
            while ( 1 )
            {
              while ( (unsigned int)sub_100205754(a1, a5, a6, a7) )
                ;
              if ( *(_QWORD *)(a1 + 5408) )
                return 1;
              if ( *(_QWORD *)(a1 + 160) == *(_QWORD *)(a1 + 248) )
                break;
              result = sub_100205888(a1, 0, 1, a1 + 5408, a1 + 5400);
              if ( !(_DWORD)result )
                return result;
            }
            if ( *(_DWORD *)(a1 + 5444) == 3 )
              break;
            v26 = *(unsigned int *)(a1 + 5440);
            if ( !(_DWORD)v26 )
            {
              *(_QWORD *)(a1 + 5440) = 0xFFFFFFFFLL;
              return 1;
            }
            if ( *a5 )
            {
              if ( v26 >= *a5 )
                v27 = *a5;
              else
                v27 = *(unsigned int *)(a1 + 5440);
              memcpy(*a6, *a4, v27);
              *a4 = (char *)*a4 + v27;
              *a3 -= v27;
              *(_DWORD *)(a1 + 5440) -= v27;
              *a6 = (char *)*a6 + v27;
              *a5 -= v27;
            }
            else
            {
              if ( (unsigned int)v26 >= 0x10 )
                v28 = 16;
              else
                v28 = (unsigned int)v26;
              *(_QWORD *)(a1 + 5400) = v19;
              memcpy((void *)(a1 + 5424), *a4, v28);
              *a4 = (char *)*a4 + v28;
              *a3 -= v28;
              *(_DWORD *)(a1 + 5440) -= v28;
              *(_QWORD *)(a1 + 5408) = v28;
            }
          }
          *(_QWORD *)(a1 + 5400) = v19;
          v20 = *(unsigned int *)(a1 + 5440);
          v21 = *(unsigned __int8 *)(a1 + 346);
          *(_WORD *)(a1 + 5424) = *(_WORD *)(a1 + 344);
          *(_WORD *)(a1 + 344) = 0;
          *(_QWORD *)(v19 + (v21 >> 3)) = *(unsigned __int8 *)(v19 + (v21 >> 3));
          *(_QWORD *)(v19 + ((v21 + 1) >> 3)) = (3LL << ((v21 + 1) & 7)) | *(unsigned __int8 *)(v19 + ((v21 + 1) >> 3));
          v22 = (v21 + 3) >> 3;
          v23 = *(unsigned __int8 *)(v19 + v22);
          *(_BYTE *)(a1 + 346) = 0;
          *(_QWORD *)(v19 + v22) = v23;
          v24 = (v21 + 4) >> 3;
          if ( (_DWORD)v20 == 1 )
          {
            v29 = 0;
          }
          else
          {
            if ( !(_DWORD)v20 )
            {
              *(_QWORD *)(v19 + v24) = *(unsigned __int8 *)(v19 + v24);
              v25 = v21 + 6;
              goto LABEL_42;
            }
            v29 = ((__clz(v20 - 1) ^ 0x18) + 8) >> 3;
          }
          *(_QWORD *)(v19 + v24) = ((unsigned __int64)v29 << ((v21 + 4) & 7)) | *(unsigned __int8 *)(v19 + v24);
          v30 = v21 + 6;
          *(_QWORD *)(v19 + (v30 >> 3)) = ((v20 - 1) << (v30 & 7)) | *(unsigned __int8 *)(v19 + (v30 >> 3));
          v25 = v30 + 8 * v29;
LABEL_42:
          *(_QWORD *)(a1 + 5408) = (v25 + 7) >> 3;
          *(_DWORD *)(a1 + 5444) = 4;
        }
      }
      if ( (unsigned int)(v17 - 3) <= 1 )
        goto LABEL_19;
    }
    return 0;
  }
  if ( a2 == 3 )
    goto LABEL_6;
  v18 = *(_DWORD *)(a1 + 5444);
  if ( (unsigned int)(v18 - 3) < 2 || v18 && *a3 )
    return 0;
  v94 = (void **)a4;
  v31 = *(_DWORD *)(a1 + 4);
  if ( v31 < 2 )
  {
    v32 = 1LL << *(_DWORD *)(a1 + 8);
    if ( *a3 >= v32 )
      v33 = 1LL << *(_DWORD *)(a1 + 8);
    else
      v33 = *a3;
    if ( v33 >= 0x20000 )
      v34 = 0x20000;
    else
      v34 = v33;
    if ( v31 == 1 )
    {
      *(_QWORD *)v90 = *(_QWORD *)(a1 + 5384);
      if ( !*(_QWORD *)v90 && v33 >> 17 )
      {
        *(_QWORD *)(a1 + 5384) = sub_100209C18(a1 + 128, 0x80000);
        __dst = (void *)sub_100209C18(a1 + 128, 0x20000);
        *(_QWORD *)(a1 + 5392) = __dst;
        *(_QWORD *)v90 = *(_QWORD *)(a1 + 5384);
        if ( *(_QWORD *)v90 )
        {
          v86 = 0;
          v87 = 0;
LABEL_122:
          if ( a2 == 2 )
            v73 = 2;
          else
            v73 = 1;
          v89 = v73;
          v91 = v32;
          while ( 1 )
          {
            while ( (unsigned int)sub_100205754(a1, a5, a6, a7) )
              ;
            if ( *(_QWORD *)(a1 + 5408) || *(_DWORD *)(a1 + 5444) || (v74 = *a3, !a2) && !v74 )
            {
              sub_100209C40(a1 + 128, v86);
              sub_100209C40(a1 + 128, v87);
              if ( *(_DWORD *)(a1 + 5444) == 1 && !*(_QWORD *)(a1 + 5408) )
              {
LABEL_158:
                *(_DWORD *)(a1 + 5444) = 0;
                *(_QWORD *)(a1 + 5400) = 0;
              }
              return 1;
            }
            v75 = v32 >= v74 ? *a3 : v32;
            v76 = a2 != 2 || v74 > v32;
            v77 = !v76;
            v96 = *(unsigned __int8 *)(a1 + 346);
            if ( a2 == 1 && !v74 )
              break;
            v79 = 2 * v75 + 503;
            v93 = *a5;
            v92 = v77;
            if ( v79 > *a5 )
              v80 = (_BYTE *)sub_100207738(a1, 2 * v75 + 503);
            else
              v80 = *a6;
            *v80 = *(_BYTE *)(a1 + 344);
            v80[1] = *(_BYTE *)(a1 + 345);
            v81 = sub_10020778C(a1, *(unsigned int *)(a1 + 4), v75, &v95);
            v82 = *v94;
            if ( *(_DWORD *)(a1 + 4) )
              sub_1001F8638(a1 + 128, v82, v75, v92, v90[0], __dst, v81, v95, (__int64)&v96);
            else
              sub_1001F371C(a1 + 128, v82, v75, v92, v81, v95, a1 + 4480, a1 + 4608, a1 + 5376, a1 + 4864, &v96, v80);
            *v94 = (char *)*v94 + v75;
            *a3 -= v75;
            v83 = v96;
            v84 = v96 >> 3;
            if ( v79 <= v93 )
            {
              *a6 = (char *)*a6 + v84;
              *a5 -= v84;
              v85 = *(_QWORD *)(a1 + 5416) + v84;
              *(_QWORD *)(a1 + 5416) = v85;
              if ( a7 )
                *a7 = v85;
            }
            else
            {
              *(_QWORD *)(a1 + 5400) = v80;
              *(_QWORD *)(a1 + 5408) = v84;
            }
            *(_WORD *)(a1 + 344) = (unsigned __int8)v80[v84];
            *(_BYTE *)(a1 + 346) = v83 & 7;
            v32 = v91;
            if ( (unsigned int)(a2 - 1) <= 1 )
            {
              v78 = v89;
              if ( v74 <= v91 )
LABEL_155:
                *(_DWORD *)(a1 + 5444) = v78;
            }
          }
          v78 = 1;
          goto LABEL_155;
        }
        goto LABEL_120;
      }
      if ( *(_QWORD *)v90 )
      {
        v86 = 0;
        v87 = 0;
        __dst = *(void **)(a1 + 5392);
        goto LABEL_122;
      }
      if ( *a3 )
      {
LABEL_120:
        v72 = sub_100209C18(a1 + 128, 4 * v34);
        __dst = (void *)sub_100209C18(a1 + 128, v34);
        v86 = v72;
        v87 = __dst;
        v90[0] = v72;
        goto LABEL_122;
      }
    }
    __dst = 0;
    v86 = 0;
    v87 = 0;
    v90[0] = 0;
    goto LABEL_122;
  }
  while ( 1 )
  {
    do
    {
      while ( 1 )
      {
        v35 = *(_QWORD *)(a1 + 160) - *(_QWORD *)(a1 + 256);
        sub_1002054C8(a1);
        v36 = 1LL << *(_DWORD *)(a1 + 12);
        v37 = v36 - v35;
        if ( v36 < v35 )
          v37 = 0;
        if ( v36 <= v35 || !*a3 )
          break;
        if ( v37 >= *a3 )
          v38 = *a3;
        else
          v38 = v37;
        v39 = v94;
        v40 = (char *)*v94;
        sub_1002054C8(a1);
        v41 = *(_DWORD *)(a1 + 188);
        if ( v41 || v38 >= *(unsigned int *)(a1 + 176) )
        {
          v55 = *(_DWORD *)(a1 + 180);
          if ( *(_DWORD *)(a1 + 184) < v55 )
          {
            v56 = (_BYTE *)sub_100209C18(a1 + 128, v55 + 2 + 7LL);
            v57 = v56;
            v58 = *(const void **)(a1 + 192);
            if ( v58 )
            {
              memcpy(v56, v58, (unsigned int)(*(_DWORD *)(a1 + 184) + 2) + 7LL);
              sub_100209C40(a1 + 128, *(_QWORD *)(a1 + 192));
            }
            v59 = 0;
            *(_DWORD *)(a1 + 184) = v55;
            *(_QWORD *)(a1 + 192) = v57;
            *(_QWORD *)(a1 + 200) = v57 + 2;
            v57[1] = 0;
            *(_BYTE *)(*(_QWORD *)(a1 + 200) - 2LL) = 0;
            do
              *(_BYTE *)(*(_QWORD *)(a1 + 200) + *(unsigned int *)(a1 + 184) + v59++) = 0;
            while ( v59 != 7 );
            *(_BYTE *)(*(_QWORD *)(a1 + 200) + (unsigned int)(*(_DWORD *)(a1 + 168) - 2)) = 0;
            *(_BYTE *)(*(_QWORD *)(a1 + 200) + (unsigned int)(*(_DWORD *)(a1 + 168) - 1)) = 0;
            v41 = *(_DWORD *)(a1 + 188);
          }
          v60 = *(unsigned int *)(a1 + 176);
          v61 = *(_DWORD *)(a1 + 172) & v41;
          if ( (unsigned int)v61 < (unsigned int)v60 )
          {
            v68 = v60 - v61;
            if ( v38 >= v68 )
              v69 = v68;
            else
              v69 = v38;
            memcpy((void *)(*(_QWORD *)(a1 + 200) + *(unsigned int *)(a1 + 168) + v61), v40, v69);
          }
          v62 = *(_QWORD *)(a1 + 200);
          if ( v38 + v61 > *(unsigned int *)(a1 + 168) )
          {
            if ( v38 >= (unsigned __int64)*(unsigned int *)(a1 + 180) - v61 )
              v70 = *(unsigned int *)(a1 + 180) - v61;
            else
              v70 = v38;
            memcpy((void *)(v62 + v61), v40, v70);
            v63 = *(void **)(a1 + 200);
            v71 = *(unsigned int *)(a1 + 168) - v61;
            v65 = v38 - v71;
            v64 = &v40[v71];
          }
          else
          {
            v63 = (void *)(v62 + v61);
            v64 = v40;
            v65 = v38;
          }
          memcpy(v63, v64, v65);
          v66 = *(_DWORD *)(a1 + 188);
          *(_BYTE *)(*(_QWORD *)(a1 + 200) - 2LL) = *(_BYTE *)(*(_QWORD *)(a1 + 200)
                                                             + (unsigned int)(*(_DWORD *)(a1 + 168) - 2));
          *(_BYTE *)(*(_QWORD *)(a1 + 200) - 1LL) = *(_BYTE *)(*(_QWORD *)(a1 + 200)
                                                             + (unsigned int)(*(_DWORD *)(a1 + 168) - 1));
          v46 = ((*(_DWORD *)(a1 + 188) & 0x7FFFFFFF) + (v38 & 0x7FFFFFFF)) | v66 & 0x80000000;
          *(_DWORD *)(a1 + 188) = v46;
          v39 = v94;
        }
        else
        {
          *(_DWORD *)(a1 + 188) = v38;
          v42 = (_BYTE *)sub_100209C18(a1 + 128, (unsigned int)(v38 + 2) + 7LL);
          v43 = v42;
          v44 = *(const void **)(a1 + 192);
          if ( v44 )
          {
            memcpy(v42, v44, (unsigned int)(*(_DWORD *)(a1 + 184) + 2) + 7LL);
            sub_100209C40(a1 + 128, *(_QWORD *)(a1 + 192));
          }
          v45 = 0;
          *(_DWORD *)(a1 + 184) = v38;
          *(_QWORD *)(a1 + 192) = v43;
          *(_QWORD *)(a1 + 200) = v43 + 2;
          v43[1] = 0;
          *(_BYTE *)(*(_QWORD *)(a1 + 200) - 2LL) = 0;
          do
            *(_BYTE *)(*(_QWORD *)(a1 + 200) + *(unsigned int *)(a1 + 184) + v45++) = 0;
          while ( v45 != 7 );
          memcpy(*(void **)(a1 + 200), v40, v38);
          v46 = *(unsigned int *)(a1 + 188);
        }
        *(_QWORD *)(a1 + 160) += v38;
        if ( v46 <= *(unsigned int *)(a1 + 172) )
        {
          v67 = (_DWORD *)(*(_QWORD *)(a1 + 200) + v46);
          *(_DWORD *)((char *)v67 + 3) = 0;
          *v67 = 0;
        }
        *v39 = (char *)*v39 + v38;
        *a3 -= v38;
      }
    }
    while ( (unsigned int)sub_100205754(a1, a5, a6, a7) );
    if ( *(_QWORD *)(a1 + 5408) )
      return 1;
    v47 = *(_DWORD *)(a1 + 5444);
    if ( v47 )
    {
      if ( v47 == 1 )
        goto LABEL_158;
      return 1;
    }
    if ( !a2 && v36 > v35 )
      return 1;
    v48 = *a3;
    if ( *a3 )
      v49 = 0;
    else
      v49 = a2 == 2;
    if ( *a3 )
      v50 = 0;
    else
      v50 = a2 == 1;
    if ( !*(_QWORD *)(a1 + 16) )
    {
      v51 = *(_QWORD *)(a1 + 160) - *(_QWORD *)(a1 + 256);
      v52 = v51 | v48;
      v53 = v51 + v48;
      if ( v53 >= 0x40000000 )
        v53 = 0x40000000;
      if ( v52 >> 30 )
        v53 = 0x40000000;
      *(_QWORD *)(a1 + 16) = v53;
    }
    result = sub_100205888(a1, v49, v50, a1 + 5408, a1 + 5400);
    if ( !(_DWORD)result )
      return result;
    if ( v50 || v49 )
    {
      if ( v49 )
        v54 = 2;
      else
        v54 = 1;
      *(_DWORD *)(a1 + 5444) = v54;
    }
  }
}
