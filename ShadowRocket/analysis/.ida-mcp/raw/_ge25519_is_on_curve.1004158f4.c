// _ge25519_is_on_curve @ 0x1004158f4
__int64 ge25519_is_on_curve()
{
  int64x2_t v1; // [xsp+0h] [xbp-130h] BYREF
  int64x2_t v2; // [xsp+10h] [xbp-120h]
  __int64 v3; // [xsp+20h] [xbp-110h]
  _BYTE v4[40]; // [xsp+28h] [xbp-108h] BYREF
  int64x2_t v5[2]; // [xsp+50h] [xbp-E0h] BYREF
  __int64 v6; // [xsp+70h] [xbp-C0h]
  _BYTE v7[40]; // [xsp+80h] [xbp-B0h] BYREF
  _BYTE v8[40]; // [xsp+A8h] [xbp-88h] BYREF
  _BYTE v9[40]; // [xsp+D0h] [xbp-60h] BYREF
  int8x16_t v10[2]; // [xsp+F8h] [xbp-38h] BYREF

  sub_100413CC4(v9);
  sub_100413CC4(v8);
  sub_100413CC4(v7);
  sub_1004141B4(v4, v8, v9);
  sub_100413E38(v4, v4, v7);
  sub_100413E38(&v1, v9, v8);
  sub_100413E38(&v1, &v1, &unk_10065B3C0);
  sub_100413CC4(v5);
  v1 = vaddq_s64(v5[0], v1);
  v2 = vaddq_s64(v5[1], v2);
  v3 += v6;
  sub_1004141B4(v4, v4, &v1);
  fe25519_tobytes(v10);
  return sodium_is_zero(v10[0].i8, 32);
}
