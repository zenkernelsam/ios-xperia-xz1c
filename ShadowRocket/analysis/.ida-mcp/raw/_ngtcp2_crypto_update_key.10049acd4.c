// _ngtcp2_crypto_update_key @ 0x10049acd4
__int64 __fastcall ngtcp2_crypto_update_key(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 *a4,
        __int64 a5,
        __int64 a6,
        __int64 *a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        rsize_t a12)
{
  _QWORD *crypto_ctx2; // x27
  int negotiated_version2; // w0
  int v19; // w25
  const char *v20; // x28
  __int64 v21; // x19
  __int64 result; // x0
  __int64 __n; // [xsp+28h] [xbp-58h]

  crypto_ctx2 = (_QWORD *)ngtcp2_conn_get_crypto_ctx2(a1);
  __n = ngtcp2_crypto_aead_keylen(crypto_ctx2);
  ngtcp2_crypto_aead_noncelen(crypto_ctx2);
  negotiated_version2 = ngtcp2_conn_get_negotiated_version2(a1);
  v19 = negotiated_version2;
  if ( negotiated_version2 == 1798521807 )
    v20 = "quicv2 ku";
  else
    v20 = "quic ku";
  if ( negotiated_version2 == 1798521807 )
    v21 = 9;
  else
    v21 = 7;
  if ( !(unsigned int)ngtcp2_crypto_hkdf_expand_label(a2, a12, crypto_ctx2 + 2, a10, a12, (__int64)v20, v21)
    && !(unsigned int)ngtcp2_crypto_derive_packet_protection_key(a5, a6, 0, v19, crypto_ctx2, crypto_ctx2 + 2, a2, a12)
    && !(unsigned int)ngtcp2_crypto_hkdf_expand_label(a3, a12, crypto_ctx2 + 2, a11, a12, (__int64)v20, v21)
    && !(unsigned int)ngtcp2_crypto_derive_packet_protection_key(a8, a9, 0, v19, crypto_ctx2, crypto_ctx2 + 2, a3, a12)
    && !(unsigned int)ngtcp2_crypto_aead_ctx_decrypt_init(a4, crypto_ctx2, a5) )
  {
    result = ngtcp2_crypto_aead_ctx_encrypt_init(a7, crypto_ctx2, a8);
    if ( !(_DWORD)result )
      return result;
    ngtcp2_crypto_aead_ctx_free(a4);
    *a4 = 0;
  }
  ngtcp2_secure_clear(a2, a12);
  ngtcp2_secure_clear(a3, a12);
  ngtcp2_secure_clear(a5, __n);
  ngtcp2_secure_clear(a8, __n);
  return 0xFFFFFFFFLL;
}
