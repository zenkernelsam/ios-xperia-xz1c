// _galMulSliceXor @ 0x1003f64f8
__int64 __fastcall galMulSliceXor(__int64 result, __int64 **a2, __int64 **a3)
{
  __int64 v3; // x8
  unsigned __int64 v4; // x9
  __int64 v5; // x10
  __int64 v6; // x13
  unsigned __int8 *v7; // x14
  int8x16_t v8; // q0
  unsigned __int8 v9; // t1
  int8x16_t v10; // q1
  unsigned __int64 v11; // x14
  unsigned __int64 v12; // x13
  __int64 v13; // x13
  int8x16_t v14; // q2
  int8x16_t *v15; // x15
  int8x16_t v16; // q6
  unsigned __int64 v17; // x15
  int8x16_t v18; // q2
  unsigned __int64 v19; // x15
  int8x16_t v20; // [xsp+0h] [xbp-20h]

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
      v20.i8[v6++] = v9;
    }
    while ( v6 != 16 );
    v10 = v20;
    if ( v4 >= 0x20 )
    {
      v13 = 0;
      v14.i64[0] = 0xF0F0F0F0F0F0F0FLL;
      v14.i64[1] = 0xF0F0F0F0F0F0F0FLL;
      do
      {
        v15 = (int8x16_t *)(v5 + v13);
        v16 = *(int8x16_t *)(v5 + v13 + 16);
        *v15 = veorq_s8(
                 veorq_s8(vqtbl1q_s8(v8, vandq_s8(*(int8x16_t *)(v3 + v13), v14)), *(int8x16_t *)(v5 + v13)),
                 vqtbl1q_s8(v10, (int8x16_t)vshrq_n_u8(*(uint8x16_t *)(v3 + v13), 4u)));
        v15[1] = veorq_s8(
                   veorq_s8(vqtbl1q_s8(v8, vandq_s8(*(int8x16_t *)(v3 + v13 + 16), v14)), v16),
                   vqtbl1q_s8(v10, (int8x16_t)vshrq_n_u8(*(uint8x16_t *)(v3 + v13 + 16), 4u)));
        v11 = v13 + 32;
        v17 = v13 + 64;
        v13 += 32;
      }
      while ( v17 <= v4 );
    }
    else
    {
      v11 = 0;
    }
    if ( (v11 | 0x10) <= v4 )
    {
      v18.i64[0] = 0xF0F0F0F0F0F0F0FLL;
      v18.i64[1] = 0xF0F0F0F0F0F0F0FLL;
      do
      {
        *(int8x16_t *)(v5 + v11) = veorq_s8(
                                     veorq_s8(
                                       vqtbl1q_s8(v8, vandq_s8(*(int8x16_t *)(v3 + v11), v18)),
                                       *(int8x16_t *)(v5 + v11)),
                                     vqtbl1q_s8(v10, (int8x16_t)vshrq_n_u8(*(uint8x16_t *)(v3 + v11), 4u)));
        v12 = v11 + 16;
        v19 = v11 + 32;
        v11 += 16LL;
      }
      while ( v19 <= v4 );
    }
    else
    {
      v12 = v11;
    }
  }
  for ( ; v12 < v4; ++v12 )
    *(_BYTE *)(v5 + v12) ^= mulTable[256 * (unsigned __int64)(unsigned int)result + *(unsigned __int8 *)(v3 + v12)];
  return result;
}
