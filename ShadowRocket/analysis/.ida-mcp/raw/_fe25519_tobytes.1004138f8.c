// _fe25519_tobytes @ 0x1004138f8
int8x16_t __fastcall fe25519_tobytes(int8x16_t *a1)
{
  __int64 v2; // x10
  __int64 v3; // x9
  int64x2_t v4; // q1
  int8x16_t result; // q0
  __int64 v6; // [xsp+0h] [xbp-40h] BYREF
  unsigned __int64 v7; // [xsp+8h] [xbp-38h]
  __int64 v8; // [xsp+10h] [xbp-30h]
  uint64x2_t v9; // [xsp+18h] [xbp-28h]

  sub_100413994(&v6);
  v2 = v8;
  v3 = (v8 << 38) | (v7 >> 13);
  a1->i64[0] = v6 | (v7 << 51);
  a1->i64[1] = v3;
  v4.i64[0] = v2;
  result = vorrq_s8(
             (int8x16_t)vshlq_u64(v9, (uint64x2_t)xmmword_10065B3B0),
             (int8x16_t)vshlq_u64((uint64x2_t)vzip1q_s64(v4, (int64x2_t)v9), (uint64x2_t)xmmword_10065B3A0));
  a1[1] = result;
  return result;
}
