// _ngtcp2_crypto_derive_and_install_rx_key @ 0x10049a0ac
__int64 __fastcall ngtcp2_crypto_derive_and_install_rx_key(
        __n128 *a1,
        _BYTE *a2,
        _BYTE *a3,
        _OWORD *a4,
        int a5,
        __int64 a6,
        __int64 a7)
{
  __int64 tls_native_handle2; // x0
  __int64 v15; // x23
  __int64 v16; // x23
  _OWORD *v17; // x20
  _BYTE *v18; // x25
  _BYTE *v19; // x24
  __int64 crypto_ctx2; // x27
  int negotiated_version2; // w19
  _BYTE *v22; // x28
  __int64 v23; // x21
  rsize_t v24; // x28
  unsigned __int64 v25; // x0
  __int64 v26; // x22
  _BYTE *v27; // x19
  _BYTE *v28; // x0
  __int64 v30; // [xsp+10h] [xbp-170h]
  __int64 v31; // [xsp+18h] [xbp-168h]
  __n128 v32[3]; // [xsp+20h] [xbp-160h] BYREF
  void *v33; // [xsp+50h] [xbp-130h] BYREF
  __int64 v34; // [xsp+58h] [xbp-128h] BYREF
  _BYTE v35[64]; // [xsp+60h] [xbp-120h] BYREF
  _BYTE v36[64]; // [xsp+A0h] [xbp-E0h] BYREF
  _BYTE v37[64]; // [xsp+E0h] [xbp-A0h] BYREF

  v33 = 0;
  v34 = 0;
  tls_native_handle2 = ngtcp2_conn_get_tls_native_handle2();
  v15 = tls_native_handle2;
  if ( a5 != 3 )
  {
    v30 = tls_native_handle2;
    v31 = a7;
    v16 = a6;
    if ( a2 )
      v22 = a2;
    else
      v22 = v37;
    if ( a3 )
      v18 = a3;
    else
      v18 = v36;
    if ( a4 )
      v17 = a4;
    else
      v17 = v35;
    if ( a5 == 1 )
    {
      if ( (unsigned int)ngtcp2_conn_is_server2(a1)
        && !(unsigned int)ngtcp2_conn_get_negotiated_version2(a1)
        && (unsigned int)ngtcp2_crypto_set_remote_transport_params((__int64)a1, v30) )
      {
        return 0xFFFFFFFFLL;
      }
    }
    else if ( a5 != 2 )
    {
      return 0xFFFFFFFFLL;
    }
    crypto_ctx2 = ngtcp2_conn_get_crypto_ctx2((__int64)a1);
    negotiated_version2 = ngtcp2_conn_get_negotiated_version2(a1);
    if ( !*(_QWORD *)crypto_ctx2 )
    {
      if ( !ngtcp2_crypto_ctx_tls((__int64)v32, v30) )
        return 0xFFFFFFFFLL;
      ngtcp2_conn_set_crypto_ctx(a1, v32);
      crypto_ctx2 = ngtcp2_conn_get_crypto_ctx2((__int64)a1);
    }
    v19 = v22;
    goto LABEL_33;
  }
  if ( (unsigned int)ngtcp2_conn_is_server2(a1) )
  {
    if ( ngtcp2_crypto_ctx_tls_early((__int64)v32, v15) )
    {
      v30 = v15;
      v31 = a7;
      v16 = a6;
      if ( a4 )
        v17 = a4;
      else
        v17 = v35;
      if ( a3 )
        v18 = a3;
      else
        v18 = v36;
      if ( a2 )
        v19 = a2;
      else
        v19 = v37;
      ngtcp2_conn_set_0rtt_crypto_ctx((__int64)a1, (__int64)v32);
      crypto_ctx2 = ngtcp2_conn_get_0rtt_crypto_ctx2((__int64)a1);
      negotiated_version2 = ngtcp2_conn_get_client_chosen_version2(a1);
LABEL_33:
      v24 = ngtcp2_crypto_aead_keylen((_QWORD *)crypto_ctx2);
      v25 = ngtcp2_crypto_aead_noncelen((_QWORD *)crypto_ctx2);
      if ( v25 <= 8 )
        v26 = 8;
      else
        v26 = v25;
      if ( (unsigned int)ngtcp2_crypto_derive_packet_protection_key(
                           (__int64)v19,
                           (__int64)v18,
                           (__int64)v17,
                           negotiated_version2,
                           (_QWORD *)crypto_ctx2,
                           (_QWORD *)(crypto_ctx2 + 16),
                           v16,
                           v31) )
        return 0xFFFFFFFFLL;
      LODWORD(v27) = (_DWORD)v17;
      if ( (unsigned int)ngtcp2_crypto_aead_ctx_decrypt_init(&v34, (_QWORD *)crypto_ctx2, (__int64)v19)
        || (unsigned int)ngtcp2_crypto_cipher_ctx_encrypt_init((int **)&v33, (int **)(crypto_ctx2 + 24), v17) )
      {
        goto LABEL_40;
      }
      if ( a5 == 1 )
      {
        if ( (unsigned int)ngtcp2_conn_install_rx_handshake_key(a1, &v34, v18, v26, &v33) )
          goto LABEL_40;
      }
      else
      {
        if ( a5 == 2 )
        {
          if ( ((unsigned int)ngtcp2_conn_is_server2(a1)
             || !(unsigned int)ngtcp2_crypto_set_remote_transport_params((__int64)a1, v30))
            && !(unsigned int)ngtcp2_conn_install_rx_key(a1, v16, v31, &v34, v18, v26, &v33) )
          {
            goto LABEL_53;
          }
LABEL_40:
          ngtcp2_crypto_cipher_ctx_free(&v33);
          ngtcp2_crypto_aead_ctx_free(&v34);
          v23 = 0xFFFFFFFFLL;
          LODWORD(v28) = (_DWORD)v19;
LABEL_41:
          ngtcp2_secure_clear((int)v28, v24);
          ngtcp2_secure_clear((int)v27, v24);
          return v23;
        }
        if ( (unsigned int)ngtcp2_conn_install_0rtt_key(a1, &v34, v18, v26, &v33) )
          goto LABEL_40;
      }
LABEL_53:
      v23 = 0;
      v27 = v35;
      v28 = v37;
      goto LABEL_41;
    }
    return 0xFFFFFFFFLL;
  }
  return 0;
}
