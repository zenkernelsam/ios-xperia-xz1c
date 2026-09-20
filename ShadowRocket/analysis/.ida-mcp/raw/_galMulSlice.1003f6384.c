// _galMulSlice @ 0x1003f6384
__int64 __fastcall galMulSlice(__int64 result, __int64 **a2, __int64 **a3)
{
  __int64 v3; // x8
  unsigned __int64 v4; // x9
  __int64 v5; // x10
  __int64 v6; // x13
  unsigned __int8 *v7; // x14
  int8x16_t v8; // q0
  unsigned __int8 v9; // t1
  int8x16_t v10; // q1
  unsigned __int64 v11; // x13
  unsigned __int64 v12; // x14
  __int64 v13; // x14
  int8x16_t v14; // q2
  int8x16_t *v15; // x15
  unsigned __int64 v16; // x15
  int8x16_t v17; // q2
  unsigned __int64 v18; // x15
  int8x16_t v19; // [xsp+0h] [xbp-20h]

  v3 = **a2;
  v4 = (*a2)[1] - v3;
  v5 = **a3;
  if ( v4 < 0x10 )
  {
    v12 = 0;
  }
  else
  {
    v6 = 0;
    v7 = &mulTable[256 * (unsigned __int64)(unsigned int)result];
    v8 = *(int8x16_t *)v7;
    do
    {
      v9 = *v7;
      v7 += 16;
      v19.i8[v6++] = v9;
    }
    while ( v6 != 16 );
    v10 = v19;
    if ( v4 >= 0x20 )
    {
      v13 = 0;
      v14.i64[0] = 0xF0F0F0F0F0F0F0FLL;
      v14.i64[1] = 0xF0F0F0F0F0F0F0FLL;
      do
      {
        v15 = (int8x16_t *)(v5 + v13);
        *v15 = veorq_s8(
                 vqtbl1q_s8(v10, (int8x16_t)vshrq_n_u8(*(uint8x16_t *)(v3 + v13), 4u)),
                 vqtbl1q_s8(v8, vandq_s8(*(int8x16_t *)(v3 + v13), v14)));
        v15[1] = veorq_s8(
                   vqtbl1q_s8(v10, (int8x16_t)vshrq_n_u8(*(uint8x16_t *)(v3 + v13 + 16), 4u)),
                   vqtbl1q_s8(v8, vandq_s8(*(int8x16_t *)(v3 + v13 + 16), v14)));
        v11 = v13 + 32;
        v16 = v13 + 64;
        v13 += 32;
      }
      while ( v16 <= v4 );
    }
    else
    {
      v11 = 0;
    }
    if ( (v11 | 0x10) <= v4 )
    {
      v17.i64[0] = 0xF0F0F0F0F0F0F0FLL;
      v17.i64[1] = 0xF0F0F0F0F0F0F0FLL;
      do
      {
        *(int8x16_t *)(v5 + v11) = veorq_s8(
                                     vqtbl1q_s8(v10, (int8x16_t)vshrq_n_u8(*(uint8x16_t *)(v3 + v11), 4u)),
                                     vqtbl1q_s8(v8, vandq_s8(*(int8x16_t *)(v3 + v11), v17)));
        v12 = v11 + 16;
        v18 = v11 + 32;
        v11 += 16LL;
      }
      while ( v18 <= v4 );
    }
    else
    {
      v12 = v11;
    }
  }
  for ( ; v12 < v4; ++v12 )
    *(_BYTE *)(v5 + v12) = mulTable[256 * (unsigned __int64)(unsigned int)result + *(unsigned __int8 *)(v3 + v12)];
  return result;
}
