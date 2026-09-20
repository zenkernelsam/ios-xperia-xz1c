// -[DLWDoqSocket setupQuic] @ 0x1001cacf4 size=0x548
bool __cdecl -[DLWDoqSocket setupQuic](DLWDoqSocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x21
  GCDSSLSessionCache *v5; // x20
  ssl_ctx_st *sslCtx; // x0
  DLWLogger *v7; // x20
  const char *v8; // x1
  __int64 v9; // x2
  DLWLogger *v10; // x19
  bool v11; // w20
  DLWDNSServer *v12; // x20
  unsigned int v13; // w21
  ssl_st *ssl; // x20
  DLWDNSServer *v15; // x21
  id v16; // x22
  DLWDNSServer *v17; // x20
  int v18; // w21
  DLWDNSServer *v19; // x20
  signed int v20; // w22
  unsigned __int8 v21; // w0
  int v22; // w9
  int v23; // w26
  int v24; // w20
  __int64 v25; // x0
  NSData *v26; // x20
  unsigned __int8 *v27; // x21
  NSData *v28; // x20
  unsigned __int8 *v29; // x22
  __int64 v30; // x0
  __int64 v31; // x21
  DLWLogger *v32; // x19
  _BYTE __dst[376]; // [xsp+28h] [xbp-488h] BYREF
  __int128 v35; // [xsp+1A0h] [xbp-310h] BYREF
  __int128 v36; // [xsp+1B0h] [xbp-300h] BYREF
  __int64 v37; // [xsp+1C0h] [xbp-2F0h]
  _BYTE v38[8]; // [xsp+1D0h] [xbp-2E0h] BYREF
  int v39; // [xsp+1D8h] [xbp-2D8h]
  __int64 v40; // [xsp+1E0h] [xbp-2D0h]
  __int64 v41; // [xsp+1F0h] [xbp-2C0h]
  __int64 v42; // [xsp+1F8h] [xbp-2B8h]
  __int64 v43; // [xsp+240h] [xbp-270h]
  char v44; // [xsp+26Ch] [xbp-244h]
  __int128 v45; // [xsp+288h] [xbp-228h]
  __int64 v46; // [xsp+2B0h] [xbp-200h] BYREF
  __int64 v47; // [xsp+2B8h] [xbp-1F8h] BYREF
  __int64 v48; // [xsp+2D0h] [xbp-1E0h] BYREF
  __int64 v49; // [xsp+2D8h] [xbp-1D8h] BYREF
  _BYTE v50[192]; // [xsp+2F0h] [xbp-1C0h] BYREF
  int64x2_t v51; // [xsp+3B0h] [xbp-100h]
  int64x2_t v52; // [xsp+3C0h] [xbp-F0h]
  __int128 v53; // [xsp+3D0h] [xbp-E0h]
  __int64 v54; // [xsp+3E0h] [xbp-D0h]
  __int64 v55; // [xsp+3F0h] [xbp-C0h]

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("dns over quic setup quic => %@"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  v5 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  self->sslCtx = -[GCDSSLSessionCache newQUICContext](v5, "newQUICContext");
  objc_release(v5);
  sslCtx = self->sslCtx;
  if ( sslCtx )
  {
    sub_10035E16C(sslCtx, 1, sub_1001CB23C);
    if ( (unsigned int)ngtcp2_crypto_boringssl_configure_client_context(self->sslCtx) && byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("dns over quic ngtcp2_crypto_openssl_configure_client_context failed"));
      objc_release(v7);
    }
    self->ssl = (ssl_st *)sub_10035A968(self->sslCtx);
    self->connRef.get_conn = sub_1001CB2E0;
    self->connRef.user_data = self;
    sub_10035F014(self->ssl, 0, &self->connRef);
    sub_10035B860(self->ssl);
    if ( (self->flags & 0x40) != 0 )
    {
      v8 = "\x02h3";
      v9 = 3;
    }
    else
    {
      v8 = "\adoq-i02\adoq-i00\x03doq\x02dq";
      v9 = 23;
    }
    sub_10035E7D0(self->ssl, v8, v9);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v13 = -[DLWDNSServer skipCertVerify](v12, "skipCertVerify");
    objc_release(v12);
    if ( v13 )
      SSL_set_verify_enabled((__int64)self->ssl, 0);
    ssl = self->ssl;
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer peer](v15, "peer"));
    SSL_set_tlsext_idna_sni((__int64)ssl, v16);
    objc_release(v16);
    objc_release(v15);
    sub_10035F2CC(self->ssl, -[DLWDoqSocket quicVersion](self, "quicVersion") != 1);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v18 = -[DLWDNSServer idleTimeout](v17, "idleTimeout");
    objc_release(v17);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v20 = -[DLWDNSServer keepAliveTimeout](v19, "keepAliveTimeout");
    objc_release(v19);
    v21 = -[DLWDNSBaseSocket keepAlive](self, "keepAlive");
    if ( v18 >= 5 )
      v22 = v20;
    else
      v22 = 20;
    if ( (v21 & (v20 < 5)) != 0 )
      v23 = 30;
    else
      v23 = v22;
    if ( 2 * v23 <= v18 )
      v24 = v18;
    else
      v24 = 2 * v23;
    v48 = 8;
    arc4random_buf(&v49, 8u);
    v46 = 8;
    arc4random_buf(&v47, 8u);
    v25 = ngtcp2_settings_default_versioned(4, v38);
    v40 = ngtcp2_system_timestamp(v25);
    v39 = 1;
    v41 = 0;
    v42 = 1200;
    v43 = 2000000000;
    v44 = 1;
    v45 = xmmword_10055F0D0;
    ngtcp2_transport_params_default_versioned(1, v50);
    v51 = vdupq_n_s64(0x20000u);
    v52 = v51;
    v53 = xmmword_10055F0E0;
    v55 = 7;
    v54 = 1000000000LL * v24;
    v37 = 0;
    v35 = 0u;
    v36 = 0u;
    v26 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket localAddress](self, "localAddress"));
    v27 = -[NSData bytes](objc_retainAutorelease(v26), "bytes");
    objc_release(v26);
    v28 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket remoteAddress](self, "remoteAddress"));
    v29 = -[NSData bytes](objc_retainAutorelease(v28), "bytes");
    objc_release(v28);
    ngtcp2_addr_init(&v35, v27, *v27);
    ngtcp2_addr_init(&v36, v29, *v29);
    memcpy(__dst, &off_10071DCE8, sizeof(__dst));
    v30 = ngtcp2_conn_client_new_versioned(
            &self->conn,
            &v48,
            &v46,
            &v35,
            -[DLWDoqSocket quicVersion](self, "quicVersion"),
            5,
            __dst,
            4,
            v38,
            1,
            v50,
            0,
            self);
    v11 = (_DWORD)v30 == 0;
    if ( (_DWORD)v30 )
    {
      if ( byte_100804E10 == 1 )
      {
        v31 = v30;
        v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v32,
          "log:format:",
          3,
          CFSTR("dns over quic ngtcp2_conn_client_new: %s"),
          ngtcp2_strerror(v31));
        objc_release(v32);
      }
    }
    else
    {
      ngtcp2_conn_set_tls_native_handle(self->conn, self->ssl);
      ngtcp2_conn_set_keep_alive_timeout(self->conn, 1000000000LL * v23);
    }
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("dns over quic newQUICContext failed"));
      objc_release(v10);
    }
    return 0;
  }
  return v11;
}