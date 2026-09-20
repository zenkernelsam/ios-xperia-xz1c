// _luaH_resize @ 0x100437750
_OWORD *__fastcall luaH_resize(__int64 a1, __int64 a2, unsigned int a3, __int64 a4)
{
  __int64 v8; // x25
  int v9; // w24
  void *v10; // x20
  __int64 v11; // x26
  __int64 v12; // x0
  __int64 v13; // x10
  unsigned __int64 v14; // x8
  unsigned __int64 v15; // x9
  uint64x2_t v16; // q0
  _DWORD *v17; // x10
  int8x16_t v18; // q3
  int16x4_t v19; // d4
  _OWORD *result; // x0
  __int64 v21; // x27
  __int64 v22; // x23
  __int64 v23; // x22
  __int64 v24; // x3
  int v25; // w23
  int v26; // w24
  __int64 v27; // x22

  v8 = *(unsigned int *)(a2 + 12);
  v9 = *(unsigned __int8 *)(a2 + 11);
  v10 = *(void **)(a2 + 24);
  v11 = a3;
  if ( (unsigned int)v8 < a3 )
  {
    v12 = luaM_realloc_(a1, *(_QWORD *)(a2 + 16), 16 * v8, 16LL * a3);
    *(_QWORD *)(a2 + 16) = v12;
    v13 = *(unsigned int *)(a2 + 12);
    if ( (unsigned int)v13 < a3 )
    {
      v14 = 0;
      v15 = (v11 - v13 + 3) & 0xFFFFFFFFFFFFFFFCLL;
      v16 = (uint64x2_t)vdupq_n_s64(v11 - v13 - 1);
      v17 = (_DWORD *)(v12 + 16 * v13 + 40);
      do
      {
        v18 = (int8x16_t)vdupq_n_s64(v14);
        v19 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v16, (uint64x2_t)vorrq_s8(v18, (int8x16_t)xmmword_10055FB00)));
        if ( (vuzp1_s16(v19, *(int16x4_t *)v16.i8).u8[0] & 1) != 0 )
          *(v17 - 8) = 0;
        if ( (vuzp1_s16(v19, *(int16x4_t *)v16.i8).i8[2] & 1) != 0 )
          *(v17 - 4) = 0;
        if ( (vuzp1_s16(
                *(int16x4_t *)v16.i8,
                (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v16, (uint64x2_t)vorrq_s8(v18, (int8x16_t)xmmword_10055FAF0)))).i32[1]
            & 1) != 0 )
        {
          *v17 = 0;
          v17[4] = 0;
        }
        v14 += 4LL;
        v17 += 16;
      }
      while ( v15 != v14 );
    }
    *(_DWORD *)(a2 + 12) = a3;
  }
  result = (_OWORD *)sub_100437974(a1, a2, a4);
  if ( (unsigned int)v8 > a3 )
  {
    *(_DWORD *)(a2 + 12) = a3;
    v21 = v8 - a3;
    v22 = v11 + 1;
    v23 = 16LL * a3;
    do
    {
      v24 = *(_QWORD *)(a2 + 16) + v23;
      if ( *(_DWORD *)(v24 + 8) )
        luaH_setint(a1, a2, v22, v24);
      ++v22;
      v23 += 16;
      --v21;
    }
    while ( v21 );
    result = (_OWORD *)luaM_realloc_(a1, *(_QWORD *)(a2 + 16), 16 * v8, 16 * v11);
    *(_QWORD *)(a2 + 16) = result;
  }
  v25 = 1 << v9;
  if ( v9 != 31 )
  {
    v26 = v25 + 1;
    v27 = (__int64)v10 + 32 * (unsigned int)(v25 - 1) + 16;
    do
    {
      if ( *(_DWORD *)(v27 - 8) )
      {
        result = (_OWORD *)luaH_set(a1, a2, v27);
        *result = *(_OWORD *)(v27 - 16);
      }
      --v26;
      v27 -= 32;
    }
    while ( v26 > 1 );
  }
  if ( v10 != &unk_1006648F0 )
    return (_OWORD *)luaM_realloc_(a1, (__int64)v10, 32LL * v25, 0);
  return result;
}
