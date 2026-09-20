// _ip6_chksum_pseudo @ 0x10043d77c
__int64 __fastcall ip6_chksum_pseudo(__int64 a1, __int64 a2, __int64 a3, int8x16_t *a4, int8x16_t *a5)
{
  int8x16_t v5; // q1
  unsigned int v6; // s0

  v5.i64[0] = 0xFFFF0000FFFFLL;
  v5.i64[1] = 0xFFFF0000FFFFLL;
  v6 = vaddvq_s32((int32x4_t)vsraq_n_u32(
                               (uint32x4_t)vaddq_s32(
                                             (int32x4_t)vsraq_n_u32(
                                                          (uint32x4_t)vandq_s8(*a4, v5),
                                                          *(uint32x4_t *)a4,
                                                          0x10u),
                                             (int32x4_t)vandq_s8(*a5, v5)),
                               *(uint32x4_t *)a5,
                               0x10u));
  return sub_10043D6B0(
           a1,
           a2,
           a3,
           ((unsigned int)(HIWORD(v6) + (unsigned __int16)v6) >> 16) + (unsigned __int16)(HIWORD(v6) + v6));
}
