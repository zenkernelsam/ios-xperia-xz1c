// _ZSTD_splitBlock @ 0x10051dd74
unsigned __int64 __fastcall ZSTD_splitBlock(unsigned __int8 *a1, unsigned __int64 a2, int a3, uint32x2_t *a4)
{
  uint32x2_t *v4; // x19
  __int64 v7; // x23
  __int64 (__fastcall *v8)(); // x24
  int v9; // w26
  unsigned __int64 v10; // x27
  unsigned __int64 v11; // x10
  uint32x2_t v12; // x8
  uint32x2_t *v13; // x12
  unsigned __int64 v14; // x13
  uint32x2_t v15; // x9
  __int64 v16; // x15
  __int64 v17; // x14
  unsigned __int64 v18; // x14
  __int64 i; // x10
  int64x2_t v20; // q0
  __int64 v21; // x8
  uint32x2_t *v22; // x10
  int64x2_t v23; // q1
  uint32x4_t *v24; // x9
  uint32x4_t v25; // t1
  uint32x4_t v26; // q3
  const double *v27; // x8
  float64x2_t v28; // q1
  int64x2_t v29; // q0
  __int64 v30; // x8
  uint32x2_t *v31; // x11
  uint32x2_t v32; // d2
  __int64 v33; // x12
  int64x2_t v34; // q2
  const double *v35; // x8
  float64x2_t v36; // q1
  unsigned __int64 v37; // x8
  int64x2_t v38; // q0
  __int64 v39; // x9
  uint32x2_t v40; // d2
  __int64 v41; // x12
  int64x2_t v42; // q2
  unsigned __int64 v43; // d0
  bool v44; // nf
  bool v45; // cc
  unsigned __int64 v46; // x8
  __int64 v47; // x9

  v4 = a4;
  if ( a3 )
  {
    v7 = a3 - 1LL;
    v8 = off_100735050[v7];
    bzero(a4, 0x2010u);
    ((void (__fastcall *)(uint32x2_t *, unsigned __int8 *, __int64))v8)(v4, a1, 0x2000);
    if ( a2 - 0x2000 >= 0x2000 )
    {
      v9 = 3;
      v10 = 0x2000;
      while ( 1 )
      {
        ((void (__fastcall *)(uint32x2_t *, unsigned __int8 *, __int64))v8)(&v4[513], &a1[v10], 0x2000);
        v11 = 0;
        v12 = v4[512];
        v13 = v4;
        v14 = 1;
        v15 = v4[1025];
        do
        {
          v16 = v13[513].u32[0];
          v17 = *(_QWORD *)&v15 * v13->u32[0] - *(_QWORD *)&v12 * v16;
          if ( v17 < 0 )
            v17 = *(_QWORD *)&v12 * v16 - *(_QWORD *)&v15 * v13->u32[0];
          v11 += v17;
          v18 = v14++ >> dword_10067670C[v7];
          v13 = (uint32x2_t *)((char *)v13 + 4);
        }
        while ( !v18 );
        if ( v11 >= (unsigned __int64)(*(_QWORD *)&v12 * (v9 + 14) * *(_QWORD *)&v15) >> 4 )
          break;
        for ( i = 0; i != 512; i += 2 )
          *(int32x4_t *)v4[i].i8 = vaddq_s32(*(int32x4_t *)v4[i].i8, *(int32x4_t *)v4[i + 513].i8);
        v4[512] = (uint32x2_t)(*(_QWORD *)&v15 + *(_QWORD *)&v12);
        v9 -= v9 > 0;
        v10 += 0x2000LL;
        if ( v10 > a2 - 0x2000 )
          return a2;
      }
      return v10;
    }
  }
  else
  {
    bzero(a4, 0x2010u);
    HIST_add((__int64)v4, a1, 512);
    HIST_add((__int64)&v4[513], &a1[a2 - 512], 512);
    v4[1025] = (uint32x2_t)512LL;
    v4[512] = (uint32x2_t)512LL;
    v20 = 0u;
    v21 = 256;
    v22 = v4;
    v23 = 0u;
    v24 = (uint32x4_t *)v4;
    do
    {
      v25 = *v24++;
      v26 = *(uint32x4_t *)v22[513].i8;
      v23 = vaddq_s64(vabsq_s64(vshlq_n_s64((int64x2_t)vsubl_high_u32(v25, v26), 9u)), v23);
      v20 = vaddq_s64(
              vabsq_s64(vshlq_n_s64((int64x2_t)vsubl_u32(*(uint32x2_t *)v25.i8, *(uint32x2_t *)v26.i8), 9u)),
              v20);
      v22 = (uint32x2_t *)v24;
      v21 -= 4;
    }
    while ( v21 );
    if ( (unsigned __int64)vaddvq_s64(vaddq_s64(v20, v23)) >= 0x38000 )
    {
      HIST_add((__int64)&v4[256], &a1[(a2 >> 1) - 256], 512);
      v4[768] = (uint32x2_t)512LL;
      v27 = (const double *)&v4[512];
      v28 = vld1q_dup_f64(v27);
      v29 = 0u;
      v30 = 256;
      v31 = v4;
      do
      {
        v32 = v31[256];
        v33 = *(_QWORD *)&v28.f64[1] * v32.u32[1];
        v34.i64[0] = *(_QWORD *)&v28.f64[0] * v32.u32[0];
        v34.i64[1] = v33;
        v29 = vaddq_s64(vabsq_s64(vsubq_s64((int64x2_t)vshll_n_u32(*v31++, 9u), v34)), v29);
        v30 -= 2;
      }
      while ( v30 );
      v35 = (const double *)&v4[1025];
      v36 = vld1q_dup_f64(v35);
      v37 = vaddvq_s64(v29);
      v38 = 0u;
      v39 = 256;
      do
      {
        v40 = v4[256];
        v41 = *(_QWORD *)&v36.f64[1] * v40.u32[1];
        v42.i64[0] = *(_QWORD *)&v36.f64[0] * v40.u32[0];
        v42.i64[1] = v41;
        v38 = vaddq_s64(vabsq_s64(vsubq_s64((int64x2_t)vshll_n_u32(v4[513], 9u), v42)), v38);
        ++v4;
        v39 -= 2;
      }
      while ( v39 );
      v43 = vaddvq_s64(v38);
      v45 = v37 > v43;
      v44 = (__int64)(v37 - v43) < 0;
      v46 = v37 - v43;
      v47 = 98304;
      if ( v45 )
        v47 = 0x8000;
      if ( v44 )
        v46 = -(__int64)v46;
      if ( v46 >= 0x15555 )
        return v47;
      else
        return 0x10000;
    }
  }
  return a2;
}
