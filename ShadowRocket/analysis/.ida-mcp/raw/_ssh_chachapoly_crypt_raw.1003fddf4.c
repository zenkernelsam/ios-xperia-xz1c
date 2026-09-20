// _ssh_chachapoly_crypt_raw @ 0x1003fddf4
__int64 __fastcall ssh_chachapoly_crypt_raw(
        _DWORD *a1,
        unsigned __int64 a2,
        __int64 *a3,
        unsigned int *a4,
        unsigned __int64 a5,
        unsigned __int64 a6,
        int a7)
{
  __int64 v13; // x4
  __int64 v14; // x5
  __int64 v15; // x6
  __int64 v16; // x7
  __int64 v17; // x4
  __int64 v18; // x5
  __int64 v19; // x6
  __int64 v20; // x7
  __int64 v21; // x4
  __int64 v22; // x5
  __int64 v23; // x6
  __int64 v24; // x7
  __int64 v25; // x4
  __int64 v26; // x5
  __int64 v27; // x6
  __int64 v28; // x7
  __int64 v29; // x4
  __int64 v30; // x5
  __int64 v31; // x6
  __int64 v32; // x7
  uint8x16_t v34; // q0
  int8x16_t v35; // q1
  int8x16_t v36; // q0
  int8x16_t v37; // q0
  __int64 v38; // [xsp+0h] [xbp-90h] BYREF
  __int64 v39; // [xsp+8h] [xbp-88h]
  __int64 v40; // [xsp+10h] [xbp-80h]
  __int64 v41; // [xsp+18h] [xbp-78h]
  int8x16_t v42; // [xsp+20h] [xbp-70h] BYREF
  __int64 v43; // [xsp+30h] [xbp-60h]
  __int64 v44; // [xsp+38h] [xbp-58h] BYREF
  __int64 v45; // [xsp+40h] [xbp-50h] BYREF
  __int64 v46; // [xsp+48h] [xbp-48h]

  v45 = bswap64(a2);
  ssh_chacha_ivsetup(a1, &v45, 0);
  ssh_chacha_encrypt_bytes(
    a1,
    &v38,
    &v38,
    0x20u,
    v13,
    v14,
    v15,
    v16,
    0,
    0,
    0,
    0,
    v42.i64[0],
    v42.i64[1],
    v43,
    1,
    v45,
    v46);
  if ( !a7 )
  {
    ssh_poly1305_auth(
      (__int64)&v42,
      a4,
      a6 + a5,
      (unsigned __int16 *)&v38,
      v17,
      v18,
      v19,
      v20,
      v38,
      v39,
      v40,
      v41,
      v42.i64[0],
      v42.u32[2],
      v42.u32[3],
      v43,
      BYTE2(v43),
      BYTE3(v43),
      HIDWORD(v43));
    v34 = (uint8x16_t)veorq_s8(*(int8x16_t *)((char *)a4 + a6 + a5), v42);
    v35 = (int8x16_t)vmovl_high_u8(v34);
    v36 = (int8x16_t)vmovl_u8(*(uint8x8_t *)v34.i8);
    v37 = (int8x16_t)vmovl_u16((uint16x4_t)vorr_s8(
                                             vorr_s8(*(int8x8_t *)v36.i8, *(int8x8_t *)v35.i8),
                                             vorr_s8(
                                               (int8x8_t)*(_OWORD *)&vextq_s8(v36, v36, 8u),
                                               (int8x8_t)*(_OWORD *)&vextq_s8(v35, v35, 8u))));
    if ( vorr_s8(*(int8x8_t *)v37.i8, (int8x8_t)*(_OWORD *)&vextq_s8(v37, v37, 8u)) )
      return 0xFFFFFFFFLL;
  }
  if ( a6 )
  {
    ssh_chacha_ivsetup(a1 + 16, &v45, 0);
    ssh_chacha_encrypt_bytes(
      a1 + 16,
      (__int64 *)a4,
      a3,
      a6,
      v21,
      v22,
      v23,
      v24,
      v38,
      v39,
      v40,
      v41,
      v42.i64[0],
      v42.i64[1],
      v43,
      v44,
      v45,
      v46);
  }
  ssh_chacha_ivsetup(a1, &v45, &v44);
  ssh_chacha_encrypt_bytes(
    a1,
    (__int64 *)((char *)a4 + a6),
    (__int64 *)((char *)a3 + a6),
    a5,
    v25,
    v26,
    v27,
    v28,
    v38,
    v39,
    v40,
    v41,
    v42.i64[0],
    v42.i64[1],
    v43,
    v44,
    v45,
    v46);
  if ( a7 )
    ssh_poly1305_auth(
      (__int64)a3 + a6 + a5,
      (unsigned int *)a3,
      a6 + a5,
      (unsigned __int16 *)&v38,
      v29,
      v30,
      v31,
      v32,
      v38,
      v39,
      v40,
      v41,
      v42.i64[0],
      v42.u32[2],
      v42.u32[3],
      v43,
      BYTE2(v43),
      BYTE3(v43),
      HIDWORD(v43));
  return 0;
}
