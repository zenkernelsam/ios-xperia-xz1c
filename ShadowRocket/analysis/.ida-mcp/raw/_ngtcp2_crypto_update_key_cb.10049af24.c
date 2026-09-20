// _ngtcp2_crypto_update_key_cb @ 0x10049af24
__int64 __fastcall ngtcp2_crypto_update_key_cb(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 *a4,
        __int64 a5,
        __int64 *a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        rsize_t a10)
{
  int updated; // w19
  _BYTE v12[64]; // [xsp+28h] [xbp-98h] BYREF
  _BYTE v13[64]; // [xsp+68h] [xbp-58h] BYREF

  updated = ngtcp2_crypto_update_key(a1, a2, a3, a4, (__int64)v13, a5, a6, (__int64)v12, a7, a8, a9, a10);
  ngtcp2_secure_clear((int)v13, 0x40u);
  ngtcp2_secure_clear((int)v12, 0x40u);
  if ( updated )
    return 4294966794LL;
  else
    return 0;
}
