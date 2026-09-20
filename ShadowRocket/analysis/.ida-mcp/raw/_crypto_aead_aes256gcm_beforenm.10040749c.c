// _crypto_aead_aes256gcm_beforenm @ 0x10040749c
__int64 __fastcall crypto_aead_aes256gcm_beforenm(__int64 a1, int8x16_t *a2)
{
  int8x16_t v2; // q1
  int8x16_t v3; // q2
  int8x16_t v5; // q3
  int8x16_t v11; // q2
  int8x16_t v12; // q6
  int8x16_t v13; // q2
  int8x16_t v14; // q4
  int8x16_t v16; // q3
  int8x16_t v17; // q5
  int8x16_t v19; // q3
  int8x16_t v20; // q4
  int8x16_t v22; // q3
  int8x16_t v23; // q5
  int8x16_t v25; // q3
  int8x16_t v26; // q4
  int8x16_t v28; // q3
  int8x16_t v29; // q5
  int8x16_t v31; // q3
  int8x16_t v32; // q4
  int8x16_t v34; // q3
  int8x16_t v35; // q5
  int8x16_t v37; // q3
  int8x16_t v38; // q4
  int8x16_t v40; // q3
  int8x16_t v41; // q5
  int8x16_t v43; // q3
  int8x16_t v44; // q4
  int8x16_t v48; // q1
  __int64 i; // x8
  int8x16_t v56; // q0
  int64x2_t v57; // q1
  uint64x2_t v58; // q1
  int8x16_t v59; // q3
  int8x16_t v60; // q3
  uint64x2_t *v61; // x8
  int8x16_t *v62; // x9
  __int64 v63; // x10
  uint64x2_t v64; // q3
  uint64x2_t v65; // q5
  int8x16_t v66; // q6
  int8x16_t v67; // q7
  int8x16_t v68; // q6
  int8x16_t v69; // q6
  uint64x2_t v70; // t1
  int8x16_t v71; // q6
  int8x16_t v72; // q6
  unsigned __int64 v73; // x11

  v3 = *a2;
  v2 = a2[1];
  *(int8x16_t *)a1 = *a2;
  *(int8x16_t *)(a1 + 16) = v2;
  _Q0 = 0u;
  v5 = veorq_s8(v2, vextq_s8((int8x16_t)0, v2, 0xCu));
  __asm { AESE            V4.16B, V0.16B }
  v11 = veorq_s8(v3, vextq_s8((int8x16_t)0, v3, 0xCu));
  v12.i64[0] = 0x100000001LL;
  v12.i64[1] = 0x100000001LL;
  v13 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v11, 8u), v11),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)veorq_s8(vqtbl1q_s8(_Q4, (int8x16_t)xmmword_10065B280), v12), 3));
  *(int8x16_t *)(a1 + 32) = v13;
  v14 = veorq_s8(v13, vextq_s8((int8x16_t)0, v13, 0xCu));
  __asm { AESE            V5.16B, V0.16B }
  v16 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v5, 8u), v5),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)vqtbl1q_s8(_Q5, (int8x16_t)xmmword_10065B290), 2));
  *(int8x16_t *)(a1 + 48) = v16;
  v17 = veorq_s8(v16, vextq_s8((int8x16_t)0, v16, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v12.i64[0] = 0x200000002LL;
  v12.i64[1] = 0x200000002LL;
  v19 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v14, 8u), v14),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)veorq_s8(vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B280), v12), 3));
  *(int8x16_t *)(a1 + 64) = v19;
  v20 = veorq_s8(v19, vextq_s8((int8x16_t)0, v19, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v22 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v17, 8u), v17),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B290), 2));
  *(int8x16_t *)(a1 + 80) = v22;
  v23 = veorq_s8(v22, vextq_s8((int8x16_t)0, v22, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v12.i64[0] = 0x400000004LL;
  v12.i64[1] = 0x400000004LL;
  v25 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v20, 8u), v20),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)veorq_s8(vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B280), v12), 3));
  *(int8x16_t *)(a1 + 96) = v25;
  v26 = veorq_s8(v25, vextq_s8((int8x16_t)0, v25, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v28 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v23, 8u), v23),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B290), 2));
  *(int8x16_t *)(a1 + 112) = v28;
  v29 = veorq_s8(v28, vextq_s8((int8x16_t)0, v28, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v12.i64[0] = 0x800000008LL;
  v12.i64[1] = 0x800000008LL;
  v31 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v26, 8u), v26),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)veorq_s8(vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B280), v12), 3));
  *(int8x16_t *)(a1 + 128) = v31;
  v32 = veorq_s8(v31, vextq_s8((int8x16_t)0, v31, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v34 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v29, 8u), v29),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B290), 2));
  *(int8x16_t *)(a1 + 144) = v34;
  v35 = veorq_s8(v34, vextq_s8((int8x16_t)0, v34, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v12.i64[0] = 0x1000000010LL;
  v12.i64[1] = 0x1000000010LL;
  v37 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v32, 8u), v32),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)veorq_s8(vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B280), v12), 3));
  *(int8x16_t *)(a1 + 160) = v37;
  v38 = veorq_s8(v37, vextq_s8((int8x16_t)0, v37, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v40 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v35, 8u), v35),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B290), 2));
  *(int8x16_t *)(a1 + 176) = v40;
  v41 = veorq_s8(v40, vextq_s8((int8x16_t)0, v40, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  v12.i64[0] = 0x2000000020LL;
  v12.i64[1] = 0x2000000020LL;
  v43 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v38, 8u), v38),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)veorq_s8(vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B280), v12), 3));
  *(int8x16_t *)(a1 + 192) = v43;
  v44 = veorq_s8(v43, vextq_s8((int8x16_t)0, v43, 0xCu));
  __asm { AESE            V3.16B, V0.16B }
  _Q2 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v41, 8u), v41),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B290), 2));
  __asm { AESE            V3.16B, V0.16B }
  v41.i64[0] = 0x4000000040LL;
  v41.i64[1] = 0x4000000040LL;
  v48 = veorq_s8(
          veorq_s8(vextq_s8((int8x16_t)0, v44, 8u), v44),
          (int8x16_t)vdupq_laneq_s32((int32x4_t)veorq_s8(vqtbl1q_s8(_Q3, (int8x16_t)xmmword_10065B280), v41), 3));
  *(int8x16_t *)(a1 + 208) = _Q2;
  *(int8x16_t *)(a1 + 224) = v48;
  __asm
  {
    AESE            V3.16B, V0.16B
    AESMC           V3.16B, V3.16B
  }
  for ( i = 16; i != 208; i += 16 )
  {
    _Q0 = *(_OWORD *)(a1 + i);
    __asm
    {
      AESE            V3.16B, V0.16B
      AESMC           V3.16B, V3.16B
    }
  }
  __asm { AESE            V3.16B, V2.16B }
  v56 = vrev64q_s8(veorq_s8(_Q3, v48));
  v57 = (int64x2_t)vextq_s8(v56, v56, 8u);
  v58 = (uint64x2_t)veorq_s8(
                      vandq_s8((int8x16_t)vdupq_laneq_s32((int32x4_t)vcltzq_s64(v57), 3), (int8x16_t)xmmword_10065B2A0),
                      (int8x16_t)vsraq_n_u64(
                                   (uint64x2_t)vaddq_s64(v57, v57),
                                   (uint64x2_t)vextq_s8((int8x16_t)0, (int8x16_t)v57, 8u),
                                   0x3Fu));
  v59 = (int8x16_t)vmull_p64(v58.u64[0], v58.u64[0]);
  v60 = veorq_s8(vextq_s8(v59, v59, 8u), (int8x16_t)vmull_p64(v59.u64[0], 0xC200000000000000LL));
  v61 = (uint64x2_t *)(a1 + 256);
  *(uint64x2_t *)(a1 + 240) = v58;
  *(int8x16_t *)(a1 + 256) = veorq_s8(
                               veorq_s8(vextq_s8(v60, v60, 8u), (int8x16_t)vmull_high_p64(v58, v58)),
                               (int8x16_t)vmull_p64(v60.u64[0], 0xC200000000000000LL));
  v62 = (int8x16_t *)(a1 + 288);
  v63 = 16;
  v64 = (uint64x2_t)vdupq_n_s64(v58.u64[0]);
  do
  {
    v65 = (uint64x2_t)v62[-2];
    v66 = veorq_s8((int8x16_t)vmull_p64(v65.u64[0], v58.u64[1]), (int8x16_t)vmull_high_p64(v65, v64));
    v67 = vextq_s8(v66, (int8x16_t)0LL, 8u);
    v68 = veorq_s8(vextq_s8((int8x16_t)0LL, v66, 8u), (int8x16_t)vmull_p64(v65.u64[0], v58.u64[0]));
    v69 = veorq_s8(vextq_s8(v68, v68, 8u), (int8x16_t)vmull_p64(v68.u64[0], 0xC200000000000000LL));
    v62[-1] = veorq_s8(
                veorq_s8(vextq_s8(v69, v69, 8u), veorq_s8(v67, (int8x16_t)vmull_high_p64(v65, v58))),
                (int8x16_t)vmull_p64(v69.u64[0], 0xC200000000000000LL));
    v70 = *v61++;
    v71 = (int8x16_t)vmull_p64(v70.u64[0], v70.u64[0]);
    v72 = veorq_s8(vextq_s8(v71, v71, 8u), (int8x16_t)vmull_p64(v71.u64[0], 0xC200000000000000LL));
    *v62 = veorq_s8(
             veorq_s8(vextq_s8(v72, v72, 8u), (int8x16_t)vmull_high_p64(v70, v70)),
             (int8x16_t)vmull_p64(v72.u64[0], 0xC200000000000000LL));
    v62 += 2;
    v73 = v63 - 14;
    v63 += 2;
  }
  while ( v73 < 0xA );
  return 0;
}
