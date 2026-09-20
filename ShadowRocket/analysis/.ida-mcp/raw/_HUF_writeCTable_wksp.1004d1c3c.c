// _HUF_writeCTable_wksp @ 0x1004d1c3c
__int64 __fastcall HUF_writeCTable_wksp(
        _BYTE *a1,
        unsigned __int64 a2,
        __int64 a3,
        unsigned int a4,
        int a5,
        __int64 a6,
        unsigned __int64 a7)
{
  unsigned __int64 v7; // x8
  unsigned __int64 v8; // x10
  __int64 v9; // x28
  unsigned __int64 v10; // x24
  __int64 v14; // x9
  __int64 v15; // x8
  uint64x2_t v16; // q0
  __int64 v17; // x9
  _BYTE *v18; // x10
  __int64 v19; // x24
  int8x16_t v20; // q17
  int16x4_t v21; // d18
  int16x4_t v22; // d18
  int16x4_t v23; // d18
  int16x4_t v24; // d18
  unsigned __int8 *v25; // x8
  _BYTE *v26; // x10
  __int64 v27; // x11
  unsigned int v28; // t1
  _BYTE *v29; // x22
  int v31; // w0
  unsigned int v32; // w27
  unsigned __int64 v33; // x0
  _BYTE *v34; // x27
  unsigned __int64 v35; // x0
  unsigned __int64 v36; // x8
  char *v37; // x9
  char v38; // w10
  char v39; // t1
  unsigned int v40; // [xsp+Ch] [xbp-54h] BYREF

  v7 = -(int)a6 & 3LL;
  v8 = a7 - v7;
  if ( a7 >= v7 )
  {
    v9 = a6 + v7;
  }
  else
  {
    v8 = 0;
    v9 = 0;
  }
  if ( v8 < 0x2EC )
    return -1;
  if ( a4 > 0xFF )
    return -46;
  *(_BYTE *)(v9 + 480) = 0;
  v14 = (unsigned int)(a5 + 1);
  if ( (unsigned int)v14 >= 2 )
  {
    v15 = 0;
    v16 = (uint64x2_t)vdupq_n_s64(v14 - 2);
    v17 = -((v14 + 14) & 0x1FFFFFFF0LL);
    v18 = (_BYTE *)(v9 + 496);
    v19 = 496;
    do
    {
      v20 = (int8x16_t)vdupq_n_s64(v19 - 496);
      v21 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v16, (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FB00)));
      if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v21, *(int16x4_t *)v16.i8), *(int8x8_t *)v16.i8).u8[0] & 1) != 0 )
        *(v18 - 15) = a5 + v15;
      if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v21, *(int16x4_t *)v16.i8), *(int8x8_t *)v16.i8).i8[1] & 1) != 0 )
        *(v18 - 14) = a5 - 1 + v15;
      if ( (vuzp1_s8(
              (int8x8_t)vuzp1_s16(
                          *(int16x4_t *)v16.i8,
                          (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                            v16,
                                                            (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FAF0)))),
              *(int8x8_t *)v16.i8).i8[2]
          & 1) != 0 )
      {
        *(v18 - 13) = a5 - 2 + v15;
        *(v18 - 12) = a5 - 3 + v15;
      }
      v22 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v16, (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FAE0)));
      if ( (vuzp1_s8(*(int8x8_t *)v16.i8, (int8x8_t)vuzp1_s16(v22, *(int16x4_t *)v16.i8)).i32[1] & 1) != 0 )
        *(v18 - 11) = a5 - 4 + v15;
      if ( (vuzp1_s8(*(int8x8_t *)v16.i8, (int8x8_t)vuzp1_s16(v22, *(int16x4_t *)v16.i8)).i8[5] & 1) != 0 )
        *(v18 - 10) = a5 - 5 + v15;
      if ( (vuzp1_s8(
              *(int8x8_t *)v16.i8,
              (int8x8_t)vuzp1_s16(
                          *(int16x4_t *)v16.i8,
                          (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                            v16,
                                                            (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FAD0))))).i8[6]
          & 1) != 0 )
      {
        *(v18 - 9) = a5 - 6 + v15;
        *(v18 - 8) = a5 - 7 + v15;
      }
      v23 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v16, (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FE10)));
      if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v23, *(int16x4_t *)v16.i8), *(int8x8_t *)v16.i8).u8[0] & 1) != 0 )
        *(v18 - 7) = a5 - 8 + v15;
      if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v23, *(int16x4_t *)v16.i8), *(int8x8_t *)v16.i8).i8[1] & 1) != 0 )
        *(v18 - 6) = a5 - 9 + v15;
      if ( (vuzp1_s8(
              (int8x8_t)vuzp1_s16(
                          *(int16x4_t *)v16.i8,
                          (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                            v16,
                                                            (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FE00)))),
              *(int8x8_t *)v16.i8).i8[2]
          & 1) != 0 )
      {
        *(v18 - 5) = a5 - 10 + v15;
        *(v18 - 4) = a5 - 11 + v15;
      }
      v24 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v16, (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FDF0)));
      if ( (vuzp1_s8(*(int8x8_t *)v16.i8, (int8x8_t)vuzp1_s16(v24, *(int16x4_t *)v16.i8)).i32[1] & 1) != 0 )
        *(v18 - 3) = a5 - 12 + v15;
      if ( (vuzp1_s8(*(int8x8_t *)v16.i8, (int8x8_t)vuzp1_s16(v24, *(int16x4_t *)v16.i8)).i8[5] & 1) != 0 )
        *(v18 - 2) = a5 - 13 + v15;
      if ( (vuzp1_s8(
              *(int8x8_t *)v16.i8,
              (int8x8_t)vuzp1_s16(
                          *(int16x4_t *)v16.i8,
                          (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                            v16,
                                                            (uint64x2_t)vorrq_s8(v20, (int8x16_t)xmmword_10055FDE0))))).i8[6]
          & 1) != 0 )
      {
        *(v18 - 1) = a5 - 14 + v15;
        *v18 = a5 - 15 + v15;
      }
      v19 += 16;
      v15 -= 16;
      v18 += 16;
    }
    while ( v17 != v15 );
  }
  if ( a4 )
  {
    v25 = (unsigned __int8 *)(a3 + 8);
    v26 = (_BYTE *)(v9 + 493);
    v27 = a4;
    do
    {
      v28 = *v25;
      v25 += 8;
      *v26++ = *(_BYTE *)(v9 + 480 + v28);
      --v27;
    }
    while ( v27 );
  }
  if ( !a2 )
    return -70;
  v40 = 12;
  if ( (-(int)v9 & 3LL) != 0 )
    return -1;
  v29 = a1 + 1;
  if ( a4 >= 2 )
  {
    v31 = HIST_count_simple((unsigned int *)(v9 + 400), &v40, (unsigned __int8 *)(v9 + 493), a4);
    if ( v31 != a4 && v31 != 1 )
    {
      v32 = FSE_optimalTableLog(6u, a4, v40);
      v33 = FSE_normalizeCount((__int16 *)(v9 + 452), v32, (unsigned int *)(v9 + 400), a4, v40, 0);
      if ( v33 > 0xFFFFFFFFFFFFFF88LL )
        return v33;
      v10 = FSE_writeNCount((__int64)(a1 + 1), a2 - 1, v9 + 452, v40, v32);
      if ( v10 > 0xFFFFFFFFFFFFFF88LL )
        return v10;
      v33 = FSE_buildCTable_wksp((_WORD *)v9, (unsigned __int16 *)(v9 + 452), v40, v32, (_WORD *)(v9 + 236), 0xA4u);
      if ( v33 > 0xFFFFFFFFFFFFFF88LL )
        return v33;
      v34 = &v29[v10];
      v35 = FSE_compress_usingCTable();
      v10 = v35;
      if ( v35 > 0xFFFFFFFFFFFFFF88LL )
        return v10;
      if ( v35 )
      {
        v10 = &v34[v35] - v29;
        if ( v10 > 0xFFFFFFFFFFFFFF88LL )
          return v10;
        if ( v10 >= 2 && v10 < a4 >> 1 )
        {
          *a1 = v10++;
          return v10;
        }
      }
    }
  }
  if ( a4 > 0x80 )
    return -1;
  v10 = ((a4 + 1) >> 1) + 1;
  if ( v10 > a2 )
    return -70;
  *a1 = a4 + 127;
  *(_BYTE *)(v9 + 493 + a4) = 0;
  if ( a4 )
  {
    v36 = 0;
    v37 = (char *)(v9 + 494);
    do
    {
      v38 = *(v37 - 1);
      v39 = *v37;
      v37 += 2;
      *v29++ = v39 + 16 * v38;
      v36 += 2LL;
    }
    while ( v36 < a4 );
  }
  return v10;
}
