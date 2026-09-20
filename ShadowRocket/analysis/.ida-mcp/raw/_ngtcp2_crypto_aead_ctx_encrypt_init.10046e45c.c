// _ngtcp2_crypto_aead_ctx_encrypt_init @ 0x10046e45c
__int64 __fastcall ngtcp2_crypto_aead_ctx_encrypt_init(__int64 *a1, _QWORD *a2, __int64 a3)
{
  __int64 v5; // x21
  __int64 v6; // x0
  __int64 v7; // x0
  __int64 v8; // x8

  v5 = *a2;
  v6 = sub_100265338(*a2);
  v7 = sub_1002653B8(v5, a3, v6, 0);
  if ( !v7 )
    return 0xFFFFFFFFLL;
  v8 = v7;
  *a1 = v8;
  return 0;
}
