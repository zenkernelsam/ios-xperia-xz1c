// _ge25519_p3_tobytes @ 0x100414a90
void __fastcall ge25519_p3_tobytes(int8x16_t *a1, __int64 a2)
{
  __int64 v4; // [xsp+0h] [xbp-B0h] BYREF
  _BYTE v5[40]; // [xsp+28h] [xbp-88h] BYREF
  _BYTE v6[40]; // [xsp+50h] [xbp-60h] BYREF
  int8x16_t v7[2]; // [xsp+78h] [xbp-38h] BYREF

  fe25519_invert((__int64)v6, a2 + 80);
  sub_100413E38(v5, a2, v6);
  sub_100413E38(&v4, a2 + 40, v6);
  fe25519_tobytes(a1);
  fe25519_tobytes(v7);
  a1[1].i8[15] ^= v7[0].i8[0] << 7;
}
