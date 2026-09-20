// _ngtcp2_crypto_derive_and_install_tx_key @ 0x10049a3d0
__int64 __fastcall ngtcp2_crypto_derive_and_install_tx_key(
        __n128 *a1,
        _BYTE *a2,
        _BYTE *a3,
        _OWORD *a4,
        int a5,
        __int64 a6,
        __int64 a7)
{
  __int64 tls_native_handle2; // x24
  __int64 v15; // x21
  __int64 crypto_ctx2; // x28
  int negotiated_version2; // w24
  _BYTE *v18; // x22
  unsigned __int64 v19; // x0
  __int64 v20; // x23
  __int64 v21; // x0
  __int64 v22; // x20
  rsize_t v23; // x20
  rsize_t __n; // [xsp+0h] [xbp-180h]
  __int64 v26; // [xsp+8h] [xbp-178h]
  __int64 v27; // [xsp+10h] [xbp-170h]
  __int64 v28; // [xsp+18h] [xbp-168h]
  __n128 v29[3]; // [xsp+20h] [xbp-160h] BYREF
  void *v30; // [xsp+50h] [xbp-130h] BYREF
  __int64 v31; // [xsp+58h] [xbp-128h] BYREF
  _BYTE v32[64]; // [xsp+60h] [xbp-120h] BYREF
  _BYTE v33[64]; // [xsp+A0h] [xbp-E0h] BYREF
  _BYTE v34[64]; // [xsp+E0h] [xbp-A0h] BYREF

  v30 = 0;
  v31 = 0;
  tls_native_handle2 = ngtcp2_conn_get_tls_native_handle2();
  if ( a5 != 3 )
  {
    if ( !a2 )
      a2 = v34;
    if ( !a3 )
      a3 = v33;
    if ( !a4 )
      a4 = v32;
    if ( a5 == 1 )
    {
      if ( (unsigned int)ngtcp2_conn_is_server2(a1)
        && !(unsigned int)ngtcp2_conn_get_negotiated_version2(a1)
        && (unsigned int)ngtcp2_crypto_set_remote_transport_params((__int64)a1, tls_native_handle2) )
      {
        return 0xFFFFFFFFLL;
      }
    }
    else if ( a5 != 2 )
    {
      return 0xFFFFFFFFLL;
    }
    v26 = tls_native_handle2;
    crypto_ctx2 = ngtcp2_conn_get_crypto_ctx2((__int64)a1);
    negotiated_version2 = ngtcp2_conn_get_negotiated_version2(a1);
    if ( *(_QWORD *)crypto_ctx2 )
    {
      v27 = a6;
      v28 = a7;
      goto LABEL_27;
    }
    if ( ngtcp2_crypto_ctx_tls((__int64)v29, v26) )
    {
      v27 = a6;
      v28 = a7;
      ngtcp2_conn_set_crypto_ctx(a1, v29);
      crypto_ctx2 = ngtcp2_conn_get_crypto_ctx2((__int64)a1);
      goto LABEL_27;
    }
    return 0xFFFFFFFFLL;
  }
  if ( !(unsigned int)ngtcp2_conn_is_server2(a1) )
  {
    if ( ngtcp2_crypto_ctx_tls_early((__int64)v29, tls_native_handle2) )
    {
      v27 = a6;
      v28 = a7;
      v26 = tls_native_handle2;
      if ( !a4 )
        a4 = v32;
      if ( !a3 )
        a3 = v33;
      if ( !a2 )
        a2 = v34;
      ngtcp2_conn_set_0rtt_crypto_ctx((__int64)a1, (__int64)v29);
      crypto_ctx2 = ngtcp2_conn_get_0rtt_crypto_ctx2((__int64)a1);
      negotiated_version2 = ngtcp2_conn_get_client_chosen_version2(a1);
LABEL_27:
      v18 = (_BYTE *)ngtcp2_crypto_aead_keylen((_QWORD *)crypto_ctx2);
      v19 = ngtcp2_crypto_aead_noncelen((_QWORD *)crypto_ctx2);
      if ( v19 <= 8 )
        v20 = 8;
      else
        v20 = v19;
      v21 = (__int64)a2;
      v22 = (__int64)a2;
      LODWORD(a2) = (_DWORD)a4;
      if ( (unsigned int)ngtcp2_crypto_derive_packet_protection_key(
                           v21,
                           (__int64)a3,
                           (__int64)a4,
                           negotiated_version2,
                           (_QWORD *)crypto_ctx2,
                           (_QWORD *)(crypto_ctx2 + 16),
                           v27,
                           v28) )
        return 0xFFFFFFFFLL;
      __n = (rsize_t)v18;
      LODWORD(v18) = v22;
      if ( (unsigned int)ngtcp2_crypto_aead_ctx_encrypt_init(&v31, (_QWORD *)crypto_ctx2, v22)
        || (unsigned int)ngtcp2_crypto_cipher_ctx_encrypt_init((int **)&v30, (int **)(crypto_ctx2 + 24), a4) )
      {
        goto LABEL_34;
      }
      if ( a5 == 1 )
      {
        if ( (unsigned int)ngtcp2_conn_install_tx_handshake_key(a1, &v31, a3, v20, &v30) )
          goto LABEL_34;
        if ( (unsigned int)ngtcp2_conn_is_server2(a1) )
        {
          v23 = __n;
          if ( !(unsigned int)sub_10049A718(a1, v26) )
          {
            v15 = 0;
            a2 = v32;
            v18 = v34;
            goto LABEL_36;
          }
LABEL_35:
          v15 = 0xFFFFFFFFLL;
LABEL_36:
          ngtcp2_secure_clear((int)v18, v23);
          ngtcp2_secure_clear((int)a2, v23);
          return v15;
        }
      }
      else
      {
        if ( a5 == 2 )
        {
          if ( !(unsigned int)ngtcp2_conn_install_tx_key(a1, v27, v28, &v31, a3, v20, &v30) )
            goto LABEL_49;
LABEL_34:
          ngtcp2_crypto_cipher_ctx_free(&v30);
          ngtcp2_crypto_aead_ctx_free(&v31);
          v23 = __n;
          goto LABEL_35;
        }
        if ( (unsigned int)ngtcp2_conn_install_0rtt_key(a1, &v31, a3, v20, &v30) )
          goto LABEL_34;
      }
LABEL_49:
      v15 = 0;
      a2 = v32;
      v18 = v34;
      v23 = __n;
      goto LABEL_36;
    }
    return 0xFFFFFFFFLL;
  }
  return 0;
}
