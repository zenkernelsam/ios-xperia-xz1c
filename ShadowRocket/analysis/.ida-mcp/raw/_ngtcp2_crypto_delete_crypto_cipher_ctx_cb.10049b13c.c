// _ngtcp2_crypto_delete_crypto_cipher_ctx_cb @ 0x10049b13c
void __fastcall ngtcp2_crypto_delete_crypto_cipher_ctx_cb(__int64 a1, void **a2)
{
  ngtcp2_crypto_cipher_ctx_free(a2);
}
