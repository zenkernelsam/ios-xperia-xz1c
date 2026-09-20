// _onigenc_strdup @ 0x1003dcf78
char *__fastcall onigenc_strdup(__int64 a1, const void *a2, int a3)
{
  int v4; // w21
  __int64 v5; // x22
  char *v6; // x0
  char *v7; // x19
  __int64 v8; // x8
  uint64x2_t v9; // q0
  char *v10; // x9
  int64x2_t v11; // q1
  int64x2_t v12; // q2
  int64x2_t v13; // q3
  int64x2_t v14; // q4
  int64x2_t v15; // q5
  int64x2_t v16; // q6
  int64x2_t v17; // q7
  int64x2_t v18; // q16
  int64x2_t v19; // q17
  int16x4_t v20; // d18
  int16x4_t v21; // d18
  int16x4_t v22; // d18
  int16x4_t v23; // d18

  v4 = a3 - (_DWORD)a2;
  v5 = *(unsigned int *)(a1 + 20);
  v6 = (char *)malloc((int)v5 + a3 - (int)a2);
  v7 = v6;
  if ( v6 )
  {
    memcpy(v6, a2, v4);
    if ( (int)v5 >= 1 )
    {
      v8 = ((_DWORD)v5 + 15) & 0xFFFFFFF0;
      v9 = (uint64x2_t)vdupq_n_s64(v5 - 1);
      v10 = &v7[v4 + 7];
      v11 = (int64x2_t)xmmword_10055FDE0;
      v12 = (int64x2_t)xmmword_10055FDF0;
      v13 = (int64x2_t)xmmword_10055FE00;
      v14 = (int64x2_t)xmmword_10055FE10;
      v15 = (int64x2_t)xmmword_10055FAD0;
      v16 = (int64x2_t)xmmword_10055FAE0;
      v17 = (int64x2_t)xmmword_10055FAF0;
      v18 = (int64x2_t)xmmword_10055FB00;
      v19 = vdupq_n_s64(0x10u);
      do
      {
        v20 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v18));
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v20, *(int16x4_t *)v9.i8), *(int8x8_t *)v9.i8).u8[0] & 1) != 0 )
          *(v10 - 7) = 0;
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v20, *(int16x4_t *)v9.i8), *(int8x8_t *)v9.i8).i8[1] & 1) != 0 )
          *(v10 - 6) = 0;
        if ( (vuzp1_s8(
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v9.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v17))),
                *(int8x8_t *)v9.i8).i8[2]
            & 1) != 0 )
        {
          *(v10 - 5) = 0;
          *(v10 - 4) = 0;
        }
        v21 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v16));
        if ( (vuzp1_s8(*(int8x8_t *)v9.i8, (int8x8_t)vuzp1_s16(v21, *(int16x4_t *)v9.i8)).i32[1] & 1) != 0 )
          *(v10 - 3) = 0;
        if ( (vuzp1_s8(*(int8x8_t *)v9.i8, (int8x8_t)vuzp1_s16(v21, *(int16x4_t *)v9.i8)).i8[5] & 1) != 0 )
          *(v10 - 2) = 0;
        if ( (vuzp1_s8(
                *(int8x8_t *)v9.i8,
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v9.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v15)))).i8[6]
            & 1) != 0 )
        {
          *(v10 - 1) = 0;
          *v10 = 0;
        }
        v22 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v14));
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v22, *(int16x4_t *)v9.i8), *(int8x8_t *)v9.i8).u8[0] & 1) != 0 )
          v10[1] = 0;
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v22, *(int16x4_t *)v9.i8), *(int8x8_t *)v9.i8).i8[1] & 1) != 0 )
          v10[2] = 0;
        if ( (vuzp1_s8(
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v9.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v13))),
                *(int8x8_t *)v9.i8).i8[2]
            & 1) != 0 )
        {
          v10[3] = 0;
          v10[4] = 0;
        }
        v23 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v12));
        if ( (vuzp1_s8(*(int8x8_t *)v9.i8, (int8x8_t)vuzp1_s16(v23, *(int16x4_t *)v9.i8)).i32[1] & 1) != 0 )
          v10[5] = 0;
        if ( (vuzp1_s8(*(int8x8_t *)v9.i8, (int8x8_t)vuzp1_s16(v23, *(int16x4_t *)v9.i8)).i8[5] & 1) != 0 )
          v10[6] = 0;
        if ( (vuzp1_s8(
                *(int8x8_t *)v9.i8,
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v9.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)v11)))).i8[6]
            & 1) != 0 )
        {
          v10[7] = 0;
          v10[8] = 0;
        }
        v16 = vaddq_s64(v16, v19);
        v17 = vaddq_s64(v17, v19);
        v18 = vaddq_s64(v18, v19);
        v15 = vaddq_s64(v15, v19);
        v14 = vaddq_s64(v14, v19);
        v13 = vaddq_s64(v13, v19);
        v12 = vaddq_s64(v12, v19);
        v10 += 16;
        v11 = vaddq_s64(v11, v19);
        v8 -= 16;
      }
      while ( v8 );
    }
  }
  return v7;
}
