// _ZSTD_buildFSETable @ 0x1004e2f40
int *__fastcall ZSTD_buildFSETable(int *result, __int64 a2, int a3, __int64 a4, __int64 a5, int a6, __int64 a7)
{
  _DWORD *v7; // x9
  unsigned __int64 v8; // x8
  __int64 v9; // x10
  __int64 v10; // x11
  unsigned int v11; // w14
  __int64 v12; // x14
  __int64 v13; // x12
  int v14; // w16
  unsigned int v15; // w13
  int v16; // w2
  __int16 v17; // w17
  _DWORD *v18; // x17
  unsigned int v19; // w15
  __int64 v20; // x13
  __int64 v21; // x14
  __int64 v22; // x16
  unsigned int v23; // w15
  __int64 v24; // x7
  unsigned __int64 v25; // x19
  unsigned __int16 v26; // w20
  unsigned __int64 v27; // x22
  uint64x2_t v28; // q1
  _QWORD *v29; // x21
  int32x2_t v30; // d2
  unsigned __int64 v31; // x11
  __int64 v32; // x12
  __int64 v33; // x12
  unsigned int v34; // w14
  unsigned int v35; // w15
  int v36; // w16
  int i; // w17
  _DWORD *v38; // x10
  __int64 v39; // x11
  __int64 v40; // x12
  unsigned int v41; // w13
  unsigned int v42; // w14

  v7 = result + 2;
  v8 = (unsigned int)(1 << a6);
  v9 = (unsigned int)(v8 - 1);
  v10 = (unsigned int)(a3 + 1);
  if ( a3 == -1 )
  {
    *result = 1;
    result[1] = a6;
    v11 = ((unsigned int)v8 >> 3) + ((unsigned int)v8 >> 1) + 3;
LABEL_23:
    v31 = 0;
    v32 = 0;
    do
    {
      v7[2 * (v32 & v9) + 1] = *(unsigned __int8 *)(a7 + v31 + 106);
      v7[2 * (((_DWORD)v32 + v11) & (unsigned int)v9) + 1] = *(unsigned __int8 *)(a7 + v31 + 107);
      v32 = ((_DWORD)v32 + 2 * v11) & (unsigned int)v9;
      v31 += 2LL;
    }
    while ( v31 < v8 );
    goto LABEL_33;
  }
  v12 = 0;
  v13 = a7 + 106;
  v14 = 1;
  v15 = v8 - 1;
  do
  {
    v16 = *(__int16 *)(a2 + 2 * v12);
    if ( v16 == -1 )
    {
      v18 = &v7[2 * v15--];
      v18[1] = v12;
      v17 = 1;
    }
    else
    {
      v17 = *(_WORD *)(a2 + 2 * v12);
      if ( 0x10000 << (a6 - 1) >> 16 <= v16 )
        v14 = 0;
    }
    *(_WORD *)(a7 + 2 * v12++) = v17;
  }
  while ( v10 != v12 );
  *result = v14;
  result[1] = a6;
  v19 = (unsigned int)v8 >> 3;
  if ( v15 == (_DWORD)v9 )
  {
    v20 = 0;
    v21 = 0;
    v22 = 0;
    v23 = v19 + 3;
    do
    {
      v24 = *(__int16 *)(a2 + 2 * v20);
      *(_QWORD *)(v13 + v21) = v22;
      if ( v24 >= 9 )
      {
        v25 = 0;
        if ( (unsigned int)v24 <= 0x10 )
          v26 = 16;
        else
          v26 = v24;
        v27 = ((unsigned __int64)v26 - 9) >> 3;
        v28 = (uint64x2_t)vdupq_n_s64(v27);
        v29 = (_QWORD *)(v13 + v21 + 16);
        do
        {
          v30 = vmovn_s64((int64x2_t)vcgeq_u64(
                                       v28,
                                       (uint64x2_t)vorrq_s8((int8x16_t)vdupq_n_s64(v25), (int8x16_t)xmmword_10055FB00)));
          if ( (v30.i8[0] & 1) != 0 )
            *(v29 - 1) = v22;
          if ( (v30.i8[4] & 1) != 0 )
            *v29 = v22;
          v25 += 2LL;
          v29 += 2;
        }
        while ( ((v27 + 2) & 0x3FFFFFFFFFFFFFFELL) != v25 );
      }
      v21 += v24;
      ++v20;
      v22 += 0x101010101010101LL;
    }
    while ( v20 != v10 );
    v11 = v23 + ((unsigned int)v8 >> 1);
    goto LABEL_23;
  }
  v33 = 0;
  v34 = 0;
  v35 = v19 + ((unsigned int)v8 >> 1) + 3;
  do
  {
    v36 = *(__int16 *)(a2 + 2 * v33);
    if ( v36 >= 1 )
    {
      for ( i = 0; i != v36; ++i )
      {
        v7[2 * v34 + 1] = v33;
        do
          v34 = (v35 + v34) & v9;
        while ( v34 > v15 );
      }
    }
    ++v33;
  }
  while ( v33 != v10 );
LABEL_33:
  v38 = result + 3;
  v39 = (unsigned int)(1 << a6);
  do
  {
    v40 = (unsigned int)*v38;
    v41 = *(unsigned __int16 *)(a7 + 2 * v40);
    *(_WORD *)(a7 + 2 * v40) = v41 + 1;
    v42 = a6 - 31 + __clz(v41);
    *((_BYTE *)v38 - 1) = v42;
    *((_WORD *)v38 - 2) = (v41 << v42) - v8;
    *((_BYTE *)v38 - 2) = *(_BYTE *)(a5 + v40);
    *v38 = *(_DWORD *)(a4 + 4 * v40);
    v38 += 2;
    --v39;
  }
  while ( v39 );
  return result;
}
