// -[DLWHTTP3Session setupQuic] @ 0x100055468 size=0x5d8
bool __cdecl -[DLWHTTP3Session setupQuic](DLWHTTP3Session *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  GCDSSLSessionCache *v5; // x20
  DLWServer *v6; // x21
  NSString *v7; // x22
  ssl_ctx_st *sslCtx; // x0
  DLWLogger *v9; // x20
  DLWServer *v10; // x20
  unsigned int v11; // w21
  DLWServer *v12; // x20
  NSString *v13; // x21
  NSUInteger v14; // x22
  ssl_st *ssl; // x21
  DLWServer *v16; // x0
  DLWServer *v17; // x20
  NSString *v18; // x0
  DLWLogger *v19; // x20
  NSString *v20; // x19
  bool v21; // w20
  NSString *v22; // x22
  DLWServer *v23; // x20
  NSString *v24; // x21
  int v25; // w22
  int v26; // w26
  __int64 v27; // x0
  DLWDispatchUDPSocket *v28; // x20
  NSData *v29; // x21
  unsigned __int8 *v30; // x22
  DLWDispatchUDPSocket *v31; // x20
  NSData *v32; // x21
  unsigned __int8 *v33; // x23
  __int64 v34; // x0
  __int64 v35; // x21
  DLWLogger *v36; // x19
  _BYTE __dst[376]; // [xsp+28h] [xbp-488h] BYREF
  __int128 v39; // [xsp+1A0h] [xbp-310h] BYREF
  __int128 v40; // [xsp+1B0h] [xbp-300h] BYREF
  __int64 v41; // [xsp+1C0h] [xbp-2F0h]
  char v42[8]; // [xsp+1C8h] [xbp-2E8h] BYREF
  int v43; // [xsp+1D0h] [xbp-2E0h]
  __int64 v44; // [xsp+1D8h] [xbp-2D8h]
  __int64 v45; // [xsp+1E8h] [xbp-2C8h]
  __int64 v46; // [xsp+1F0h] [xbp-2C0h]
  __int64 v47; // [xsp+238h] [xbp-278h]
  char v48; // [xsp+264h] [xbp-24Ch]
  __int128 v49; // [xsp+280h] [xbp-230h]
  __int16 v50; // [xsp+2ACh] [xbp-204h] BYREF
  char v51; // [xsp+2AEh] [xbp-202h]
  __int64 v52; // [xsp+2B0h] [xbp-200h] BYREF
  __int64 v53; // [xsp+2B8h] [xbp-1F8h] BYREF
  __int64 v54; // [xsp+2D0h] [xbp-1E0h] BYREF
  __int64 v55; // [xsp+2D8h] [xbp-1D8h] BYREF
  _BYTE v56[192]; // [xsp+2F0h] [xbp-1C0h] BYREF
  int64x2_t v57; // [xsp+3B0h] [xbp-100h]
  int64x2_t v58; // [xsp+3C0h] [xbp-F0h]
  __int128 v59; // [xsp+3D0h] [xbp-E0h]
  __int64 v60; // [xsp+3E0h] [xbp-D0h]
  __int64 v61; // [xsp+3F0h] [xbp-C0h]

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("http3 setup quic => %@"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  v5 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer tlsProfile](v6, "tlsProfile"));
  self->sslCtx = -[GCDSSLSessionCache newQUICContextWithTLSProfile:](v5, "newQUICContextWithTLSProfile:", v7);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  sslCtx = self->sslCtx;
  if ( sslCtx )
  {
    sub_10035E16C(sslCtx, 1, sub_100055A40);
    if ( (unsigned int)ngtcp2_crypto_boringssl_configure_client_context(self->sslCtx) && byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v9,
        "log:format:",
        3,
        CFSTR("http3 ngtcp2_crypto_openssl_configure_client_context failed"));
      objc_release(v9);
    }
    self->ssl = (ssl_st *)sub_10035A968(self->sslCtx);
    self->connRef.get_conn = sub_100055AE4;
    self->connRef.user_data = self;
    sub_10035F014(self->ssl, 0, &self->connRef);
    sub_10035B860(self->ssl);
    v51 = 51;
    v50 = 26626;
    sub_10035E7D0(self->ssl, &v50, 3);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v11 = -[DLWServer allowInsecure](v10, "allowInsecure");
    objc_release(v10);
    if ( v11 )
      SSL_set_verify_enabled((__int64)self->ssl, 0);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v12, "peer"));
    v14 = -[NSString length](v13, "length");
    objc_release(v13);
    objc_release(v12);
    ssl = self->ssl;
    v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v17 = v16;
    if ( v14 )
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v16, "peer"));
    else
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v16, "host"));
    v22 = v18;
    SSL_set_tlsext_idna_sni((__int64)ssl, v18);
    objc_release(v22);
    objc_release(v17);
    sub_10035F2CC(self->ssl, -[DLWHTTP3Session quicVersion](self, "quicVersion") != 1);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWServer keepalive](v23, "keepalive"));
    v25 = -[NSString intValue](v24, "intValue");
    objc_release(v24);
    objc_release(v23);
    if ( v25 >= 5 )
      v26 = v25;
    else
      v26 = 30;
    v54 = 8;
    arc4random_buf(&v55, 8u);
    v52 = 8;
    arc4random_buf(&v53, 8u);
    v27 = ngtcp2_settings_default_versioned(4, v42);
    v44 = ngtcp2_system_timestamp(v27);
    v43 = 1;
    v45 = 0;
    v46 = 1200;
    v47 = 2000000000;
    v48 = 1;
    v49 = xmmword_10055F0D0;
    ngtcp2_transport_params_default_versioned(1, v56);
    v57 = vdupq_n_s64(0x20000u);
    v58 = v57;
    v59 = xmmword_10055F0E0;
    v61 = 7;
    v60 = 2000000000LL * v26;
    v41 = 0;
    v39 = 0u;
    v40 = 0u;
    v28 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket localAddress](v28, "localAddress"));
    v30 = -[NSData bytes](objc_retainAutorelease(v29), "bytes");
    objc_release(v29);
    objc_release(v28);
    v31 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    v32 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket remoteAddress](v31, "remoteAddress"));
    v33 = -[NSData bytes](objc_retainAutorelease(v32), "bytes");
    objc_release(v32);
    objc_release(v31);
    ngtcp2_addr_init(&v39, v30, *v30);
    ngtcp2_addr_init(&v40, v33, *v33);
    memcpy(__dst, &off_1007199D0, sizeof(__dst));
    v34 = ngtcp2_conn_client_new_versioned(
            &self->conn,
            &v54,
            &v52,
            &v39,
            -[DLWHTTP3Session quicVersion](self, "quicVersion"),
            5,
            __dst,
            4,
            v42,
            1,
            v56,
            0,
            self);
    v21 = (_DWORD)v34 == 0;
    if ( (_DWORD)v34 )
    {
      if ( byte_100804E10 == 1 )
      {
        v35 = v34;
        v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v36, "log:format:", 3, CFSTR("http3 ngtcp2_conn_client_new: %s"), ngtcp2_strerror(v35));
        objc_release(v36);
      }
    }
    else
    {
      ngtcp2_conn_set_tls_native_handle(self->conn, self->ssl);
      ngtcp2_conn_set_keep_alive_timeout(self->conn, 1000000000LL * v26);
    }
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v19,
        "log:format:",
        3,
        CFSTR("http3 session <%@> newQUICContextWithTLSProfile failed"),
        v20);
      objc_release(v20);
      objc_release(v19);
    }
    return 0;
  }
  return v21;
}