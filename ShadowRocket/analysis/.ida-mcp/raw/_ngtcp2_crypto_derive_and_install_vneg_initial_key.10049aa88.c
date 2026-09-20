// _ngtcp2_crypto_derive_and_install_vneg_initial_key @ 0x10049aa88
__int64 __fastcall ngtcp2_crypto_derive_and_install_vneg_initial_key(
        __int64 a1,
        __int64 a2,
        char *a3,
        char *a4,
        char *a5,
        char *a6,
        char *a7,
        char *a8,
        char *a9,
        char *a10,
        unsigned int a11,
        __int64 *a12)
{
  char *v18; // x23
  char *v20; // x19
  int is_server2; // w0
  char *v22; // x2
  char *v23; // x27
  char *v24; // x26
  char *v25; // x25
  char *v26; // x24
  __int64 result; // x0
  __int64 initial_crypto_ctx2; // [xsp+10h] [xbp-150h]
  void *v29; // [xsp+28h] [xbp-138h] BYREF
  __int64 v30; // [xsp+30h] [xbp-130h] BYREF
  void *v31; // [xsp+38h] [xbp-128h] BYREF
  __int64 v32; // [xsp+40h] [xbp-120h] BYREF
  char v33; // [xsp+48h] [xbp-118h] BYREF
  char v34; // [xsp+58h] [xbp-108h] BYREF
  char v35; // [xsp+64h] [xbp-FCh] BYREF
  char v36; // [xsp+74h] [xbp-ECh] BYREF
  char v37; // [xsp+84h] [xbp-DCh] BYREF
  char v38; // [xsp+90h] [xbp-D0h] BYREF
  char v39; // [xsp+A0h] [xbp-C0h] BYREF
  char v40; // [xsp+C0h] [xbp-A0h] BYREF
  char v41; // [xsp+E0h] [xbp-80h] BYREF

  v18 = (char *)a2;
  v20 = a9;
  initial_crypto_ctx2 = ngtcp2_conn_get_initial_crypto_ctx2(a1, a2);
  v31 = 0;
  v32 = 0;
  v29 = 0;
  v30 = 0;
  is_server2 = ngtcp2_conn_is_server2(a1);
  if ( !v18 )
    v18 = &v41;
  if ( !a3 )
    a3 = &v40;
  if ( a4 )
    v22 = a4;
  else
    v22 = &v39;
  if ( a5 )
    v23 = a5;
  else
    v23 = &v38;
  if ( !a6 )
    a6 = &v37;
  if ( a7 )
    v24 = a7;
  else
    v24 = &v36;
  if ( a8 )
    v25 = a8;
  else
    v25 = &v35;
  if ( !a9 )
    v20 = &v34;
  if ( a10 )
    v26 = a10;
  else
    v26 = &v33;
  if ( (unsigned int)ngtcp2_crypto_derive_initial_secrets((__int64)v18, (__int64)a3, v22, a11, a12, is_server2 != 0)
    || (unsigned int)ngtcp2_crypto_derive_packet_protection_key(
                       (__int64)v23,
                       (__int64)a6,
                       (__int64)v24,
                       a11,
                       (_QWORD *)initial_crypto_ctx2,
                       (_QWORD *)(initial_crypto_ctx2 + 16),
                       (__int64)v18,
                       32)
    || (unsigned int)ngtcp2_crypto_derive_packet_protection_key(
                       (__int64)v25,
                       (__int64)v20,
                       (__int64)v26,
                       a11,
                       (_QWORD *)initial_crypto_ctx2,
                       (_QWORD *)(initial_crypto_ctx2 + 16),
                       (__int64)a3,
                       32) )
  {
    return 0xFFFFFFFFLL;
  }
  if ( (unsigned int)ngtcp2_crypto_aead_ctx_decrypt_init(&v32, (_QWORD *)initial_crypto_ctx2, (__int64)v23)
    || (unsigned int)ngtcp2_crypto_cipher_ctx_encrypt_init((int **)&v31, (int **)(initial_crypto_ctx2 + 24), v24)
    || (unsigned int)ngtcp2_crypto_aead_ctx_encrypt_init(&v30, (_QWORD *)initial_crypto_ctx2, (__int64)v25)
    || (unsigned int)ngtcp2_crypto_cipher_ctx_encrypt_init((int **)&v29, (int **)(initial_crypto_ctx2 + 24), v26)
    || (result = ngtcp2_conn_install_vneg_initial_key(a1, a11, &v32, a6, &v31, &v30, v20, &v29, 12), (_DWORD)result) )
  {
    ngtcp2_crypto_cipher_ctx_free(&v29);
    ngtcp2_crypto_aead_ctx_free(&v30);
    ngtcp2_crypto_cipher_ctx_free(&v31);
    ngtcp2_crypto_aead_ctx_free(&v32);
    return 0xFFFFFFFFLL;
  }
  return result;
}
