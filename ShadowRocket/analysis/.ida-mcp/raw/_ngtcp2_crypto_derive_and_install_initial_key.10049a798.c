// _ngtcp2_crypto_derive_and_install_initial_key @ 0x10049a798
__int64 __fastcall ngtcp2_crypto_derive_and_install_initial_key(
        __int64 a1,
        char *a2,
        char *a3,
        char *a4,
        char *a5,
        char *a6,
        char *a7,
        char *a8,
        char *a9,
        char *a10,
        int a11,
        __int64 *a12)
{
  char *v20; // x19
  char *v21; // x9
  char *v22; // x27
  char *v23; // x25
  char *v24; // x24
  const char *v26; // x2
  __int64 v27; // [xsp+18h] [xbp-198h]
  int is_server2; // [xsp+20h] [xbp-190h]
  __int64 v29; // [xsp+30h] [xbp-180h] BYREF
  void *v30; // [xsp+38h] [xbp-178h] BYREF
  __int64 v31; // [xsp+40h] [xbp-170h] BYREF
  void *v32; // [xsp+48h] [xbp-168h] BYREF
  __int64 v33; // [xsp+50h] [xbp-160h] BYREF
  __int64 v34[2]; // [xsp+58h] [xbp-158h] BYREF
  __int64 v35[2]; // [xsp+68h] [xbp-148h] BYREF
  __int64 v36; // [xsp+78h] [xbp-138h] BYREF
  int *v37[3]; // [xsp+80h] [xbp-130h] BYREF
  char v38; // [xsp+98h] [xbp-118h] BYREF
  char v39; // [xsp+A8h] [xbp-108h] BYREF
  char v40; // [xsp+B4h] [xbp-FCh] BYREF
  char v41; // [xsp+C4h] [xbp-ECh] BYREF
  char v42; // [xsp+D4h] [xbp-DCh] BYREF
  char v43; // [xsp+E0h] [xbp-D0h] BYREF
  char v44; // [xsp+F0h] [xbp-C0h] BYREF
  char v45; // [xsp+110h] [xbp-A0h] BYREF
  char v46; // [xsp+130h] [xbp-80h] BYREF

  v20 = a10;
  v32 = 0;
  v33 = 0;
  v30 = 0;
  v31 = 0;
  v29 = 0;
  is_server2 = ngtcp2_conn_is_server2(a1);
  ngtcp2_crypto_ctx_initial(v35);
  if ( !a2 )
    a2 = &v46;
  if ( !a3 )
    a3 = &v45;
  if ( !a4 )
    a4 = &v44;
  if ( a5 )
    v21 = a5;
  else
    v21 = &v43;
  if ( !a6 )
    a6 = &v42;
  if ( a7 )
    v22 = a7;
  else
    v22 = &v41;
  if ( a8 )
    v23 = a8;
  else
    v23 = &v40;
  if ( a9 )
    v24 = a9;
  else
    v24 = &v39;
  if ( !a10 )
    v20 = &v38;
  v27 = (__int64)v21;
  ngtcp2_conn_set_initial_crypto_ctx(a1, (__int64)v35);
  if ( (unsigned int)ngtcp2_crypto_derive_initial_secrets((__int64)a2, (__int64)a3, a4, a11, a12, is_server2 != 0)
    || (unsigned int)ngtcp2_crypto_derive_packet_protection_key(
                       v27,
                       (__int64)a6,
                       (__int64)v22,
                       a11,
                       v35,
                       &v36,
                       (__int64)a2,
                       32)
    || (unsigned int)ngtcp2_crypto_derive_packet_protection_key(
                       (__int64)v23,
                       (__int64)v24,
                       (__int64)v20,
                       a11,
                       v35,
                       &v36,
                       (__int64)a3,
                       32) )
  {
    return 0xFFFFFFFFLL;
  }
  if ( (unsigned int)ngtcp2_crypto_aead_ctx_decrypt_init(&v33, v35, v27)
    || (unsigned int)ngtcp2_crypto_cipher_ctx_encrypt_init((int **)&v32, v37, v22)
    || (unsigned int)ngtcp2_crypto_aead_ctx_encrypt_init(&v31, v35, (__int64)v23)
    || (unsigned int)ngtcp2_crypto_cipher_ctx_encrypt_init((int **)&v30, v37, v20)
    || !is_server2
    && !(unsigned int)ngtcp2_conn_after_retry2(a1)
    && ((ngtcp2_crypto_aead_retry(v34), a11 != 1798521807)
      ? (v26 = "\xBE\fi\v\x9FfWZ\x1DvkT\xE3\x68\xC8N")
      : (v26 = "\x8F\xB4\xB0\x1BV\xACH\xE2\x60\xFB\xCB\xCE\xAD|̒"),
        (unsigned int)ngtcp2_crypto_aead_ctx_encrypt_init(&v29, v34, (__int64)v26))
    || (unsigned int)ngtcp2_conn_install_initial_key(a1, &v33, a6, &v32, &v31, v24, &v30, 12) )
  {
    ngtcp2_crypto_aead_ctx_free(&v29);
    ngtcp2_crypto_cipher_ctx_free(&v30);
    ngtcp2_crypto_aead_ctx_free(&v31);
    ngtcp2_crypto_cipher_ctx_free(&v32);
    ngtcp2_crypto_aead_ctx_free(&v33);
    return 0xFFFFFFFFLL;
  }
  if ( v29 )
    ngtcp2_conn_set_retry_aead(a1, v34, &v29);
  return 0;
}
