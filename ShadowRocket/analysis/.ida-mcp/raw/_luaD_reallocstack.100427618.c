// _luaD_reallocstack @ 0x100427618
__int64 __fastcall luaD_reallocstack(__int64 a1, int a2)
{
  __int64 v4; // x23
  __int64 v5; // x20
  __int64 v6; // x22
  __int64 result; // x0
  unsigned __int64 v8; // x8
  uint64x2_t v9; // q0
  _DWORD *v10; // x10
  int8x16_t v11; // q3
  int16x4_t v12; // d4
  _QWORD *i; // x8
  __int64 j; // x8
  __int64 v15; // x9
  __int64 v16; // x11

  v4 = *(int *)(a1 + 184);
  v5 = *(_QWORD *)(a1 + 56);
  v6 = a2;
  result = luaM_realloc_();
  *(_QWORD *)(a1 + 56) = result;
  if ( (int)v4 < a2 )
  {
    v8 = 0;
    v9 = (uint64x2_t)vdupq_n_s64(v6 - v4 - 1);
    v10 = (_DWORD *)(result + 16 * v4 + 40);
    do
    {
      v11 = (int8x16_t)vdupq_n_s64(v8);
      v12 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)vorrq_s8(v11, (int8x16_t)xmmword_10055FB00)));
      if ( (vuzp1_s16(v12, *(int16x4_t *)v9.i8).u8[0] & 1) != 0 )
        *(v10 - 8) = 0;
      if ( (vuzp1_s16(v12, *(int16x4_t *)v9.i8).i8[2] & 1) != 0 )
        *(v10 - 4) = 0;
      if ( (vuzp1_s16(
              *(int16x4_t *)v9.i8,
              (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v9, (uint64x2_t)vorrq_s8(v11, (int8x16_t)xmmword_10055FAF0)))).i32[1]
          & 1) != 0 )
      {
        *v10 = 0;
        v10[4] = 0;
      }
      v8 += 4LL;
      v10 += 16;
    }
    while ( ((v6 - v4 + 3) & 0xFFFFFFFFFFFFFFFCLL) != v8 );
  }
  *(_DWORD *)(a1 + 184) = a2;
  *(_QWORD *)(a1 + 48) = result + 16 * v6 - 80;
  *(_QWORD *)(a1 + 16) = result + *(_QWORD *)(a1 + 16) - v5;
  for ( i = *(_QWORD **)(a1 + 64); i; i = (_QWORD *)i[2] )
    *i = result + *i - v5;
  for ( j = *(_QWORD *)(a1 + 32); j; j = *(_QWORD *)(j + 16) )
  {
    v15 = *(_QWORD *)(a1 + 56);
    v16 = v15 + *(_QWORD *)(j + 8) - v5;
    *(_QWORD *)j = v15 + *(_QWORD *)j - v5;
    *(_QWORD *)(j + 8) = v16;
    if ( (*(_BYTE *)(j + 66) & 2) != 0 )
      *(_QWORD *)(j + 32) = v15 + *(_QWORD *)(j + 32) - v5;
  }
  return result;
}
