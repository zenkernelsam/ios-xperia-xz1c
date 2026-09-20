// _ngtcp2_crypto_hkdf_expand_label @ 0x100499cb4
__int64 __fastcall ngtcp2_crypto_hkdf_expand_label(
        __int64 a1,
        __int64 a2,
        _QWORD *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  _BYTE v12[247]; // [xsp+11h] [xbp-13Fh] BYREF

  __memcpy_chk(v12, a6, a7, 247);
  v12[a7] = 0;
  return ngtcp2_crypto_hkdf_expand(a1, a2, a3);
}
