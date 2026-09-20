// _ge25519_frombytes_negate_vartime @ 0x10041470c
__int64 __fastcall ge25519_frombytes_negate_vartime(__int64 a1, __int64 a2)
{
  unsigned __int64 v4; // x9
  unsigned __int64 v5; // x10
  unsigned __int64 v6; // x11
  unsigned __int64 v7; // x12
  __int64 v8; // x20
  __int64 v9; // x22
  __int64 v10; // x8
  int64x2_t v11; // q1
  _BYTE v13[40]; // [xsp+28h] [xbp-138h] BYREF
  _OWORD v14[2]; // [xsp+50h] [xbp-110h] BYREF
  _BYTE v15[40]; // [xsp+78h] [xbp-E8h] BYREF
  int64x2_t v16; // [xsp+A0h] [xbp-C0h] BYREF
  int64x2_t v17; // [xsp+B0h] [xbp-B0h]
  __int64 v18; // [xsp+C0h] [xbp-A0h]
  _OWORD v19[2]; // [xsp+D0h] [xbp-90h] BYREF
  int8x16_t v20[2]; // [xsp+100h] [xbp-60h] BYREF
  __int64 v21; // [xsp+120h] [xbp-40h]

  v4 = *(_QWORD *)(a2 + 6);
  v5 = *(_QWORD *)(a2 + 12);
  v6 = *(_QWORD *)(a2 + 19);
  v7 = *(_QWORD *)(a2 + 24);
  *(_QWORD *)(a1 + 40) = *(_QWORD *)a2 & 0x7FFFFFFFFFFFFLL;
  v8 = a1 + 40;
  *(_QWORD *)(a1 + 48) = (v4 >> 3) & 0x7FFFFFFFFFFFFLL;
  *(_QWORD *)(a1 + 56) = (v5 >> 6) & 0x7FFFFFFFFFFFFLL;
  *(_QWORD *)(a1 + 64) = (v6 >> 1) & 0x7FFFFFFFFFFFFLL;
  *(_QWORD *)(a1 + 72) = (v7 >> 12) & 0x7FFFFFFFFFFFFLL;
  *(_QWORD *)(a1 + 80) = 1;
  v9 = a1 + 80;
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  sub_100413CC4(v19);
  sub_100413E38(&v16, v19, &unk_10065B3C0);
  sub_1004141B4(v19, v19, v9);
  v10 = *(_QWORD *)(a1 + 112) + v18;
  v11 = vaddq_s64(*(int64x2_t *)(a1 + 96), v17);
  v16 = vaddq_s64(v16, (int64x2_t)xmmword_100560E60);
  v17 = v11;
  v18 = v10;
  sub_100413CC4(v15);
  sub_100413E38(v15, v15, &v16);
  sub_100413CC4(a1);
  sub_100413E38(a1, a1, &v16);
  sub_100413E38(a1, a1, v19);
  sub_100414494(a1, a1);
  sub_100413E38(a1, a1, v15);
  sub_100413E38(a1, a1, v19);
  sub_100413CC4(v14);
  sub_100413E38(v14, v14, &v16);
  sub_1004141B4(v13, v14, v19);
  fe25519_tobytes(v20);
  if ( !(unsigned int)sodium_is_zero(v20[0].i8, 32) )
  {
    fe25519_tobytes(v20);
    if ( !(unsigned int)sodium_is_zero(v20[0].i8, 32) )
      return 0xFFFFFFFFLL;
    sub_100413E38(a1, a1, &unk_10065B3E8);
  }
  fe25519_tobytes(v20);
  if ( (v20[0].i8[0] & 1) == *(unsigned __int8 *)(a2 + 31) >> 7 )
  {
    v21 = 0;
    memset(v20, 0, sizeof(v20));
    sub_1004141B4(a1, v20, a1);
  }
  sub_100413E38(a1 + 120, a1, v8);
  return 0;
}
