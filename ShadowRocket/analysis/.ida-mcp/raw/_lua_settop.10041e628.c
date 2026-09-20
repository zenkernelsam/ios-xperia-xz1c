// _lua_settop @ 0x10041e628
__int64 __fastcall lua_settop(__int64 result, unsigned int a2)
{
  __int64 v2; // x10
  unsigned __int64 v3; // x8
  unsigned __int64 v4; // x11
  unsigned __int64 v5; // x9
  unsigned __int64 v6; // x10
  unsigned __int64 v7; // x10
  uint64x2_t v8; // q2
  __int64 v9; // x10
  _DWORD *v10; // x11
  int8x16_t v11; // q3
  int16x4_t v12; // d4

  if ( (a2 & 0x80000000) != 0 )
  {
    v3 = *(_QWORD *)(result + 16) + 16LL * (int)a2 + 16;
  }
  else
  {
    v2 = **(_QWORD **)(result + 32);
    v3 = v2 + 16LL * a2 + 16;
    v4 = *(_QWORD *)(result + 16);
    if ( v4 < v3 )
    {
      v5 = 0;
      v6 = v2 + 16LL * a2 + 16;
      if ( v6 <= v4 + 16 )
        v6 = v4 + 16;
      v7 = (v6 + ~v4) >> 4;
      v8 = (uint64x2_t)vdupq_n_s64(v7);
      v9 = (v7 + 4) & 0x1FFFFFFFFFFFFFFCLL;
      v10 = (_DWORD *)(v4 + 40);
      do
      {
        v11 = (int8x16_t)vdupq_n_s64(v5);
        v12 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v8, (uint64x2_t)vorrq_s8(v11, (int8x16_t)xmmword_10055FB00)));
        if ( (vuzp1_s16(v12, (int16x4_t)2LL).u8[0] & 1) != 0 )
          *(v10 - 8) = 0;
        if ( (vuzp1_s16(v12, (int16x4_t)2LL).i8[2] & 1) != 0 )
          *(v10 - 4) = 0;
        if ( (vuzp1_s16(
                (int16x4_t)2LL,
                (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v8, (uint64x2_t)vorrq_s8(v11, (int8x16_t)xmmword_10055FAF0)))).i32[1]
            & 1) != 0 )
        {
          *v10 = 0;
          v10[4] = 0;
        }
        v5 += 4LL;
        v10 += 16;
      }
      while ( v9 != v5 );
    }
  }
  *(_QWORD *)(result + 16) = v3;
  return result;
}
