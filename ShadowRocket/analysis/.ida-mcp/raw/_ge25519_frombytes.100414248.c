// _ge25519_frombytes @ 0x100414248
__int64 __fastcall ge25519_frombytes(__int64 a1, __int64 a2)
{
  __int64 v4; // x9
  __int64 v5; // x10
  __int64 v6; // x11
  unsigned __int64 v7; // x12
  __int64 v8; // x21
  __int64 v9; // x22
  __int64 v10; // x8
  int64x2_t v11; // q1
  int is_zero; // w23
  _BYTE v14[40]; // [xsp+0h] [xbp-1A0h] BYREF
  _BYTE v15[40]; // [xsp+28h] [xbp-178h] BYREF
  int64x2_t v16; // [xsp+50h] [xbp-150h]
  int64x2_t v17; // [xsp+60h] [xbp-140h]
  __int64 v18; // [xsp+70h] [xbp-130h]
  _BYTE v19[40]; // [xsp+78h] [xbp-128h] BYREF
  int64x2_t v20[2]; // [xsp+A0h] [xbp-100h] BYREF
  __int64 v21; // [xsp+C0h] [xbp-E0h]
  int64x2_t v22; // [xsp+D0h] [xbp-D0h] BYREF
  int64x2_t v23; // [xsp+E0h] [xbp-C0h]
  __int64 v24; // [xsp+F0h] [xbp-B0h]
  int64x2_t v25[2]; // [xsp+100h] [xbp-A0h] BYREF
  __int64 v26; // [xsp+120h] [xbp-80h]
  int8x16_t v27[2]; // [xsp+130h] [xbp-70h] BYREF
  __int64 v28; // [xsp+150h] [xbp-50h]

  v4 = (*(_QWORD *)(a2 + 6) >> 3) & 0x7FFFFFFFFFFFFLL;
  v5 = (*(_QWORD *)(a2 + 12) >> 6) & 0x7FFFFFFFFFFFFLL;
  v6 = (*(_QWORD *)(a2 + 19) >> 1) & 0x7FFFFFFFFFFFFLL;
  v7 = *(_QWORD *)(a2 + 24);
  *(_QWORD *)(a1 + 40) = *(_QWORD *)a2 & 0x7FFFFFFFFFFFFLL;
  v8 = a1 + 40;
  *(_QWORD *)(a1 + 48) = v4;
  *(_QWORD *)(a1 + 56) = v5;
  *(_QWORD *)(a1 + 64) = v6;
  *(_QWORD *)(a1 + 72) = (v7 >> 12) & 0x7FFFFFFFFFFFFLL;
  *(_QWORD *)(a1 + 80) = 1;
  v9 = a1 + 80;
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  sub_100413CC4(v25);
  sub_100413E38(&v22, v25, &unk_10065B3C0);
  sub_1004141B4(v25, v25, v9);
  v10 = *(_QWORD *)(a1 + 112) + v24;
  v11 = vaddq_s64(*(int64x2_t *)(a1 + 96), v23);
  v22 = vaddq_s64(v22, (int64x2_t)xmmword_100560E60);
  v23 = v11;
  v24 = v10;
  sub_100413E38(a1, v25, &v22);
  sub_100414494(a1, a1);
  sub_100413E38(a1, v25, a1);
  sub_100413CC4(v20);
  sub_100413E38(v20, v20, &v22);
  sub_1004141B4(v19, v20, v25);
  v16 = vaddq_s64(v25[0], v20[0]);
  v17 = vaddq_s64(v25[1], v20[1]);
  v18 = v26 + v21;
  fe25519_tobytes(v27);
  LODWORD(v9) = sodium_is_zero(v27[0].i8, 32);
  fe25519_tobytes(v27);
  is_zero = sodium_is_zero(v27[0].i8, 32);
  sub_100413E38(v14, a1, &unk_10065B3E8);
  sub_1004146C8(a1, v14, (unsigned int)(1 - v9));
  v28 = 0;
  memset(v27, 0, sizeof(v27));
  sub_1004141B4(v15, v27, a1);
  fe25519_tobytes(v27);
  sub_1004146C8(a1, v15, v27[0].i8[0] & 1 ^ (*(unsigned __int8 *)(a2 + 31) >> 7));
  sub_100413E38(a1 + 120, a1, v8);
  return (is_zero | (unsigned int)v9) - 1;
}
