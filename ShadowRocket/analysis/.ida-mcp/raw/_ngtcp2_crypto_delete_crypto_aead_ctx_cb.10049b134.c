// _ngtcp2_crypto_delete_crypto_aead_ctx_cb @ 0x10049b134
__int64 __fastcall ngtcp2_crypto_delete_crypto_aead_ctx_cb(__int64 a1, __int64 *a2)
{
  return ngtcp2_crypto_aead_ctx_free(a2);
}
