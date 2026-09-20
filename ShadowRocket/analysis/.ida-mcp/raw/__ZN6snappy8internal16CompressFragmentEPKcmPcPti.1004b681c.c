// __ZN6snappy8internal16CompressFragmentEPKcmPcPti @ 0x1004b681c
size_t __fastcall snappy::internal::CompressFragment(
        snappy::internal *this,
        const char *a2,
        size_t a3,
        char *a4,
        unsigned __int16 *a5)
{
  unsigned int v5; // w9
  char v6; // w26
  snappy::internal *v8; // x19
  const char *v9; // x28
  const char *v11; // x15
  const char *v12; // x27
  snappy::internal *v13; // x22
  snappy::internal *v14; // x9
  int v15; // w10
  unsigned int v16; // w8
  snappy::internal *v17; // x25
  unsigned int v18; // w11
  snappy::internal *v19; // x23
  int v20; // w12
  bool v21; // zf
  unsigned int v22; // w8
  unsigned int v23; // w9
  char v24; // w10
  size_t v25; // x9
  __int64 v26; // x11
  size_t v27; // x20
  size_t v28; // x24
  const char *v29; // x9
  _QWORD *v30; // x8
  unsigned __int64 v31; // x25
  __int64 v32; // x9
  __int64 v33; // x10
  __int64 *v34; // x11
  __int64 v35; // x13
  __int64 v36; // t1
  unsigned __int64 v37; // x10
  signed __int64 v38; // x11
  _BOOL4 v39; // w28
  unsigned __int64 v40; // x24
  unsigned __int64 v41; // x8
  int v42; // w9
  unsigned __int64 v43; // x9
  int v44; // w9
  int v45; // w8
  int v46; // w8
  unsigned int v47; // w10
  int v48; // w11
  unsigned int v49; // w8
  unsigned int v50; // w10
  char v51; // w9
  size_t v52; // x10
  __int64 v53; // x11
  size_t v54; // x20
  size_t v55; // x21
  const char *v57; // [xsp+0h] [xbp-60h]
  const char *v58; // [xsp+8h] [xbp-58h]

  if ( (unsigned __int64)a2 > 0x10000 )
    sub_10052C534(this);
  if ( ((unsigned int)a5 & ((_DWORD)a5 - 1)) != 0 )
    sub_10052C50C(this);
  v5 = 32 - (__clz((unsigned int)a5) ^ 0x1F);
  if ( (_DWORD)a5 )
    v6 = v5;
  else
    v6 = 33;
  if ( 0xFFFFFFFF >> v6 != (_DWORD)a5 - 1 )
    sub_10052C380(this);
  v8 = this;
  v9 = &a2[(_QWORD)this];
  if ( (unsigned __int64)a2 >= 0xF )
  {
    v11 = v9 - 15;
    v12 = v9 - 8;
    v13 = this;
    v57 = v9 - 15;
    v58 = &a2[(_QWORD)this];
LABEL_9:
    v14 = (snappy::internal *)((char *)v13 + 1);
    v15 = *(_DWORD *)((char *)v13 + 1);
    v16 = 32;
    while ( 1 )
    {
      v17 = v14;
      v14 = (snappy::internal *)((char *)v14 + (v16 >> 5));
      if ( v14 > (snappy::internal *)v11 )
        break;
      v18 = (unsigned int)(506832829 * v15) >> v6;
      v19 = (snappy::internal *)((char *)v8 + *(unsigned __int16 *)&a4[2 * v18]);
      if ( v19 >= v17 )
        sub_10052C3A8();
      v16 += v16 >> 5;
      v20 = *(_DWORD *)v14;
      *(_WORD *)&a4[2 * v18] = (_WORD)v17 - (_WORD)v8;
      v21 = v15 == *(_DWORD *)v19;
      v15 = v20;
      if ( v21 )
      {
        if ( (char *)v13 + 16 > v9 )
          sub_10052C4E4();
        v22 = (_DWORD)v17 - (_DWORD)v13;
        if ( (int)v17 - (int)v13 <= 0 )
          sub_10052C4BC();
        v23 = v22 - 1;
        if ( v22 > 0x10 )
        {
          if ( v22 > 0x3C )
          {
            v26 = (__clz(v23) >> 3) ^ 3;
            v24 = (4 * v26) | 0xF0;
            *(_DWORD *)(a3 + 1) = v23;
            v25 = a3 + 1 + v26;
          }
          else
          {
            v24 = 4 * v23;
            v25 = a3;
          }
          *(_BYTE *)a3 = v24;
          v27 = v25 + 1;
          v28 = v22 & 0x7FFFFFFF;
          memcpy((void *)(v25 + 1), v13, v28);
          a3 = v27 + v28;
        }
        else
        {
          *(_BYTE *)a3 = 4 * v23;
          *(_OWORD *)(a3 + 1) = *(_OWORD *)v13;
          a3 += 1LL + (v22 & 0x1F);
        }
        v13 = v17;
        while ( 1 )
        {
          v29 = (char *)v13 + 4;
          if ( v9 < (const char *)v13 + 4 )
            sub_10052C494();
          v30 = (_QWORD *)((char *)v19 + 4);
          if ( v12 >= v29 )
          {
            v32 = *(_QWORD *)v29;
            if ( *v30 != v32 )
            {
              v31 = __clz(__rbit64(v32 ^ *v30)) >> 3;
              v39 = 1;
              goto LABEL_42;
            }
            v29 = (char *)v13 + 12;
            v31 = 8;
          }
          else
          {
            v31 = 0;
          }
          if ( v29 > v12 )
          {
LABEL_33:
            if ( v29 < v9 )
            {
              v37 = &v9[v31] - v29;
              v38 = v9 - v29;
              while ( *((unsigned __int8 *)v30 + v31) == *(unsigned __int8 *)v29 )
              {
                ++v29;
                ++v31;
                if ( !--v38 )
                {
                  v31 = v37;
                  break;
                }
              }
            }
            v39 = v31 < 8;
          }
          else
          {
            v33 = -(__int64)v31;
            v34 = (__int64 *)((char *)v19 + v31 + 4);
            while ( 1 )
            {
              v36 = *v34++;
              v35 = v36;
              if ( *(_QWORD *)v29 != v36 )
                break;
              v29 += 8;
              v33 -= 8;
              if ( v29 > v12 )
              {
                v31 = -v33;
                goto LABEL_33;
              }
            }
            if ( !v33 )
              sub_10052C3D0();
            v39 = 0;
            v31 = (__clz(__rbit64(v35 ^ *(_QWORD *)v29)) >> 3) - v33;
          }
LABEL_42:
          v40 = v31 + 4;
          if ( memcmp(v13, v19, v31 + 4) )
            sub_10052C3F8();
          v41 = v13 - v19;
          if ( v39 )
          {
            if ( v40 >= 0xC )
              sub_10052C444();
            if ( v31 >= 0xFFFFFFFFFFFFFFFCLL )
              sub_10052C46C();
            if ( v41 >= 0x10000 )
              sub_10052C420();
            v42 = 4 * v40;
            if ( v41 > 0x7FF )
            {
              *(_DWORD *)a3 = v42 + ((_DWORD)v41 << 8) - 2;
              a3 += 3LL;
            }
            else
            {
              *(_BYTE *)a3 = (((unsigned int)v41 >> 3) & 0xE0) + v42 - 15;
              *(_BYTE *)(a3 + 1) = v41;
              a3 += 2LL;
            }
            v9 = v58;
            goto LABEL_70;
          }
          if ( v40 < 0xC )
            sub_10052C444();
          if ( v40 < 0x44 )
          {
            v43 = v31 + 4;
            v9 = v58;
          }
          else
          {
            v9 = v58;
            if ( v41 >> 16 )
              sub_10052C420();
            v43 = v31 + 4;
            do
            {
              *(_DWORD *)a3 = ((_DWORD)v41 << 8) | 0xFE;
              a3 += 3LL;
              v43 -= 64LL;
            }
            while ( v43 > 0x43 );
          }
          if ( v43 < 0x41 )
          {
            if ( v43 > 0xB )
            {
              if ( v41 >= 0x10000 )
                sub_10052C420();
              v45 = ((_DWORD)v41 << 8) + 4 * v43;
              goto LABEL_69;
            }
            if ( v41 >= 0x10000 )
              sub_10052C420();
          }
          else
          {
            if ( v41 >= 0x10000 )
              sub_10052C420();
            *(_DWORD *)a3 = ((_DWORD)v41 << 8) | 0xEE;
            a3 += 3LL;
            LODWORD(v43) = v43 - 60;
          }
          v44 = 4 * v43;
          if ( v41 > 0x7FF )
          {
            v45 = v44 + ((_DWORD)v41 << 8);
LABEL_69:
            *(_DWORD *)a3 = v45 - 2;
            a3 += 3LL;
            goto LABEL_70;
          }
          *(_BYTE *)a3 = (((unsigned int)v41 >> 3) & 0xE0) + v44 - 15;
          *(_BYTE *)(a3 + 1) = v41;
          a3 += 2LL;
LABEL_70:
          v13 = (snappy::internal *)((char *)v13 + v40);
          v11 = v57;
          if ( v13 >= (snappy::internal *)v57 )
            goto LABEL_73;
          *(_WORD *)&a4[2 * ((unsigned int)(506832829 * *(_DWORD *)((char *)v13 - 1)) >> v6)] = (_WORD)v13
                                                                                              - (_WORD)v8
                                                                                              - 1;
          v46 = *(_DWORD *)v13;
          v47 = (unsigned int)(506832829 * *(_DWORD *)v13) >> v6;
          v19 = (snappy::internal *)((char *)v8 + *(unsigned __int16 *)&a4[2 * v47]);
          v48 = *(_DWORD *)v19;
          *(_WORD *)&a4[2 * v47] = (_WORD)v13 - (_WORD)v8;
          if ( v46 != v48 )
            goto LABEL_9;
        }
      }
    }
LABEL_73:
    v8 = v13;
  }
  if ( v8 < (snappy::internal *)v9 )
  {
    v49 = (_DWORD)v9 - (_DWORD)v8;
    if ( (int)v9 - (int)v8 <= 0 )
      sub_10052C4BC();
    v50 = v49 - 1;
    if ( v49 > 0x3C )
    {
      v53 = (__clz(v50) >> 3) ^ 3;
      v51 = (4 * v53) | 0xF0;
      *(_DWORD *)(a3 + 1) = v50;
      v52 = a3 + 1 + v53;
    }
    else
    {
      v51 = 4 * v50;
      v52 = a3;
    }
    *(_BYTE *)a3 = v51;
    v54 = v52 + 1;
    v55 = v49 & 0x7FFFFFFF;
    memcpy((void *)(v52 + 1), v8, v55);
    return v54 + v55;
  }
  return a3;
}
