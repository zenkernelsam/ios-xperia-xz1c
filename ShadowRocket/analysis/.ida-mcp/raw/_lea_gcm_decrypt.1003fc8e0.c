// _lea_gcm_decrypt @ 0x1003fc8e0
__int64 __fastcall lea_gcm_decrypt(
        __int64 a1,
        unsigned __int64 *a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 *a7,
        const void *a8,
        __int64 a9)
{
  bool v10; // cc
  char v11; // w8
  bool v14; // zf
  char v15; // w8
  unsigned __int64 v16; // x22
  __int64 result; // x0
  unsigned __int64 v21; // x8
  int8x16_t v22; // q0
  unsigned __int64 v23; // x8
  char v24; // w23
  char v25[772]; // [xsp+Ch] [xbp-394h] BYREF
  int8x16_t v26; // [xsp+310h] [xbp-90h] BYREF
  __int64 v27; // [xsp+328h] [xbp-78h] BYREF
  int v28; // [xsp+330h] [xbp-70h]
  __int16 v29; // [xsp+334h] [xbp-6Ch]
  char v30; // [xsp+336h] [xbp-6Ah]
  char v31; // [xsp+337h] [xbp-69h]
  _QWORD v32[2]; // [xsp+338h] [xbp-68h] BYREF

  v32[0] = 0;
  v32[1] = 0;
  v30 = 0;
  v29 = 0;
  if ( a1 )
    v10 = 0;
  else
    v10 = a4 > 0x10;
  v11 = v10;
  if ( !a3
    || (v11 & 1) != 0
    || (!a5 ? (v14 = a6 == 0) : (v14 = 1),
        v14 ? (v15 = 0) : (v15 = 1),
        (v16 = a4 - 16, a4 < 0x10) || (v15 & 1) != 0 || !a7 || !a8 || (unsigned int)lea_set_key(v25, a8, a9)) )
  {
    result = 0xFFFFFFFFLL;
    if ( !a2 )
      return result;
    v21 = 0;
    goto LABEL_22;
  }
  lea_encrypt_block((__int64)v25, v32, (int *)v32);
  v27 = *a7;
  v28 = *((_DWORD *)a7 + 2);
  v31 = 1;
  sub_1003FC7AC(v25, &v26, v32, &v27, a5, a6, a3, v16);
  v22 = veorq_s8(*(int8x16_t *)(a3 + v16), v26);
  *(int8x8_t *)v22.i8 = vorr_s8(*(int8x8_t *)v22.i8, (int8x8_t)*(_OWORD *)&vextq_s8(v22, v22, 8u));
  v23 = v22.i64[0] | HIDWORD(v22.i64[0]) | ((unsigned __int64)(v22.i64[0] | HIDWORD(v22.i64[0])) >> 16);
  v24 = v23 | BYTE1(v23);
  if ( !v22.i64[0] )
  {
    sub_1003FC618(v25, a1, a3, v16, &v27);
    result = 0;
    if ( !a2 )
      return result;
LABEL_28:
    if ( v24 )
      v21 = 0;
    else
      v21 = v16;
LABEL_22:
    *a2 = v21;
    return result;
  }
  result = 0xFFFFFFFFLL;
  if ( a2 )
    goto LABEL_28;
  return result;
}
