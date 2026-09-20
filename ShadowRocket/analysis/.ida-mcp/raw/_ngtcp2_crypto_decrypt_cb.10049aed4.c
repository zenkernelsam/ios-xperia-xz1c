// _ngtcp2_crypto_decrypt_cb @ 0x10049aed4
__int64 __fastcall ngtcp2_crypto_decrypt_cb(
        __int64 a1,
        _QWORD *a2,
        __int64 *a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  if ( (unsigned int)ngtcp2_crypto_decrypt(a1, a2, a3, a4, a5, a6, a7, a8, a9) )
    return 4294967078LL;
  else
    return 0;
}
