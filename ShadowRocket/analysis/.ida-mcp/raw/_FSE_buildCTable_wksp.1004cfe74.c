// _FSE_buildCTable_wksp @ 0x1004cfe74
__int64 __fastcall FSE_buildCTable_wksp(
        _WORD *a1,
        unsigned __int16 *a2,
        int a3,
        int a4,
        _WORD *a5,
        unsigned __int64 a6)
{
  unsigned __int64 v6; // x9
  __int64 v7; // x8
  __int64 v8; // x14
  __int64 v10; // x12
  unsigned int v11; // w13
  unsigned __int8 *v12; // x11
  __int64 v13; // x10
  __int64 v14; // x15
  _WORD *v15; // x16
  __int64 v16; // x17
  unsigned int v17; // w14
  int v18; // w6
  __int16 v19; // w5
  __int64 v20; // x15
  __int64 v21; // x16
  __int64 v22; // x17
  unsigned __int8 *v23; // x14
  __int64 v24; // x6
  unsigned __int64 v25; // x7
  unsigned __int16 v26; // w19
  unsigned __int64 v27; // x21
  uint64x2_t v28; // q1
  unsigned __int8 *v29; // x20
  int32x2_t v30; // d2
  unsigned __int64 v31; // x15
  __int64 v32; // x16
  unsigned __int8 *v33; // x14
  unsigned __int8 v34; // t1
  __int64 v35; // x15
  unsigned int v36; // w16
  int v37; // w17
  int i; // w2
  __int64 v39; // x13
  int v40; // w14
  int v41; // t1
  __int64 v42; // x16
  int v43; // w11
  int v44; // w9
  _DWORD *v45; // x8
  int v46; // w15
  int v47; // t1
  unsigned int v49; // w16

  v6 = (unsigned int)(1 << a4);
  LODWORD(v7) = (unsigned int)v6 >> 1;
  if ( a4 )
    v7 = (unsigned int)v7;
  else
    v7 = 1;
  v8 = (unsigned int)(a3 + 2);
  if ( ((2 * ((1LL << a4) + v8)) & 0xFFFFFFFFFFFFFFFCLL) + 8 > a6 )
    return -44;
  v10 = (unsigned int)(v6 - 1);
  v11 = ((unsigned int)v6 >> 3) + ((unsigned int)v6 >> 1) + 3;
  *a1 = a4;
  v12 = (unsigned __int8 *)&a5[(unsigned int)v8];
  a1[1] = a3;
  *a5 = 0;
  v13 = (unsigned int)(a3 + 1);
  if ( a3 == -1 )
  {
    a5[(unsigned int)v13] = v6 + 1;
    v23 = &v12[(unsigned int)v6];
  }
  else
  {
    v14 = 0;
    if ( (unsigned int)v8 <= 2 )
      v8 = 2;
    else
      v8 = (unsigned int)v8;
    v15 = a5 + 1;
    v16 = v8 - 1;
    v17 = v6 - 1;
    do
    {
      v18 = a2[v14];
      v19 = *(v15 - 1);
      if ( v18 == 0xFFFF )
      {
        *v15 = v19 + 1;
        v12[v17--] = v14;
      }
      else
      {
        *v15 = v19 + v18;
      }
      ++v15;
      ++v14;
    }
    while ( v16 != v14 );
    a5[(unsigned int)v13] = v6 + 1;
    if ( v17 != (_DWORD)v10 )
    {
      v35 = 0;
      v36 = 0;
      do
      {
        v37 = (__int16)a2[v35];
        if ( v37 >= 1 )
        {
          for ( i = 0; i != v37; ++i )
          {
            v12[v36] = v35;
            do
              v36 = (v36 + v11) & v10;
            while ( v36 > v17 );
          }
        }
        ++v35;
      }
      while ( v35 != v13 );
      goto LABEL_40;
    }
    v20 = 0;
    v21 = 0;
    v22 = 0;
    v23 = &v12[(unsigned int)v6];
    do
    {
      v24 = (__int16)a2[v20];
      *(_QWORD *)&v23[v21] = v22;
      if ( v24 >= 9 )
      {
        v25 = 0;
        if ( (unsigned int)v24 <= 0x10 )
          v26 = 16;
        else
          v26 = v24;
        v27 = ((unsigned __int64)v26 - 9) >> 3;
        v28 = (uint64x2_t)vdupq_n_s64(v27);
        v29 = &v23[v21 + 16];
        do
        {
          v30 = vmovn_s64((int64x2_t)vcgeq_u64(
                                       v28,
                                       (uint64x2_t)vorrq_s8((int8x16_t)vdupq_n_s64(v25), (int8x16_t)xmmword_10055FB00)));
          if ( (v30.i8[0] & 1) != 0 )
            *((_QWORD *)v29 - 1) = v22;
          if ( (v30.i8[4] & 1) != 0 )
            *(_QWORD *)v29 = v22;
          v25 += 2LL;
          v29 += 16;
        }
        while ( ((v27 + 2) & 0x3FFFFFFFFFFFFFFELL) != v25 );
      }
      v21 += v24;
      ++v20;
      v22 += 0x101010101010101LL;
    }
    while ( v20 != v13 );
  }
  v31 = 0;
  v32 = 0;
  v33 = v23 + 1;
  do
  {
    v12[v32 & v10] = *(v33 - 1);
    v34 = *v33;
    v33 += 2;
    v12[((_DWORD)v32 + v11) & (unsigned int)v10] = v34;
    v32 = ((_DWORD)v32 + 2 * v11) & (unsigned int)v10;
    v31 += 2LL;
  }
  while ( v31 < v6 );
LABEL_40:
  v39 = (unsigned int)(1 << a4);
  v40 = 1 << a4;
  do
  {
    v41 = *v12++;
    v42 = (unsigned __int16)a5[v41];
    a5[v41] = v42 + 1;
    a1[v42 + 2] = v40++;
    --v39;
  }
  while ( v39 );
  v43 = 0;
  v44 = (a4 << 16) - v6;
  if ( (unsigned int)v13 <= 1 )
    v13 = 1;
  else
    v13 = (unsigned int)v13;
  v45 = &a1[2 * v7 + 4];
  do
  {
    v47 = *a2++;
    v46 = v47;
    if ( v47 == 0xFFFF || v46 == 1 )
    {
      *(v45 - 1) = v43 - 1;
      *v45 = v44;
      ++v43;
    }
    else if ( v46 )
    {
      v49 = __clz((__int16)v46 - 1);
      *(v45 - 1) = v43 - (__int16)v46;
      *v45 = ((a4 - 31 + v49) << 16) - ((__int16)v46 << (a4 - 31 + v49));
      v43 += (__int16)v46;
    }
    else
    {
      *v45 = v44 + 0x10000;
    }
    v45 += 2;
    --v13;
  }
  while ( v13 );
  return 0;
}
