// _ngtcp2_crypto_cipher_ctx_free @ 0x10046e578
void __fastcall ngtcp2_crypto_cipher_ctx_free(void **a1)
{
  void *v1; // x0

  v1 = *a1;
  if ( v1 )
    free(v1);
}
