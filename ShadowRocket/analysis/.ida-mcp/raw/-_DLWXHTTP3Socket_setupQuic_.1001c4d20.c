// -[DLWXHTTP3Socket setupQuic] @ 0x1001c4d20
bool __cdecl -[DLWXHTTP3Socket setupQuic](DLWXHTTP3Socket *self, SEL a2)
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
  DLWXHTTPConfig *v12; // x20
  NSString *v13; // x21
  NSUInteger v14; // x22
  DLWXHTTPConfig *v15; // x20
  NSString *v16; // x21
  DLWXHTTPConfig *v17; // x22
  NSString *v18; // x23
  NSComparisonResult v19; // x24
  ssl_st *ssl; // x22
  NSString *v21; // x0
  DLWServer *v22; // x20
  NSString *v23; // x21
  NSUInteger v24; // x23
  DLWServer *v25; // x0
  DLWLogger *v26; // x20
  NSString *v27; // x19
  bool v28; // w20
  DLWXHTTPConfig *v29; // x20
  DLWXHTTPXmuxConfig *v30; // x21
  __int64 v31; // x22
  __int64 v32; // x24
  __int64 v33; // x0
  DLWDispatchUDPSocket *v34; // x20
  NSData *v35; // x21
  unsigned __int8 *v36; // x22
  DLWDispatchUDPSocket *v37; // x20
  NSData *v38; // x21
  unsigned __int8 *v39; // x23
  __int64 v40; // x0
  __int64 v41; // x21
  DLWLogger *v42; // x19
  _BYTE __dst[376]; // [xsp+28h] [xbp-488h] BYREF
  __int128 v45; // [xsp+1A0h] [xbp-310h] BYREF
  __int128 v46; // [xsp+1B0h] [xbp-300h] BYREF
  __int64 v47; // [xsp+1C0h] [xbp-2F0h]
  char v48[8]; // [xsp+1C8h] [xbp-2E8h] BYREF
  int v49; // [xsp+1D0h] [xbp-2E0h]
  __int64 v50; // [xsp+1D8h] [xbp-2D8h]
  __int64 v51; // [xsp+1E8h] [xbp-2C8h]
  __int64 v52; // [xsp+1F0h] [xbp-2C0h]
  __int64 v53; // [xsp+238h] [xbp-278h]
  char v54; // [xsp+264h] [xbp-24Ch]
  __int128 v55; // [xsp+280h] [xbp-230h]
  __int16 v56; // [xsp+2ACh] [xbp-204h] BYREF
  char v57; // [xsp+2AEh] [xbp-202h]
  __int64 v58; // [xsp+2B0h] [xbp-200h] BYREF
  __int64 v59; // [xsp+2B8h] [xbp-1F8h] BYREF
  __int64 v60; // [xsp+2D0h] [xbp-1E0h] BYREF
  __int64 v61; // [xsp+2D8h] [xbp-1D8h] BYREF
  _BYTE v62[192]; // [xsp+2F0h] [xbp-1C0h] BYREF
  int64x2_t v63; // [xsp+3B0h] [xbp-100h]
  int64x2_t v64; // [xsp+3C0h] [xbp-F0h]
  __int128 v65; // [xsp+3D0h] [xbp-E0h]
  __int64 v66; // [xsp+3E0h] [xbp-D0h]
  __int64 v67; // [xsp+3F0h] [xbp-C0h]

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("xhttp h3 setup quic => %@"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  v5 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer tlsProfile](v6, "tlsProfile"));
  self->sslCtx = -[GCDSSLSessionCache newQUICContextWithTLSProfile:](v5, "newQUICContextWithTLSProfile:", v7);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  sslCtx = self->sslCtx;
  if ( sslCtx )
  {
    sub_10035E16C(sslCtx, 1, sub_1001C53F8);
    if ( (unsigned int)ngtcp2_crypto_boringssl_configure_client_context(self->sslCtx) && byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v9,
        "log:format:",
        3,
        CFSTR("xhttp h3 ngtcp2_crypto_openssl_configure_client_context failed"));
      objc_release(v9);
    }
    self->ssl = (ssl_st *)sub_10035A968(self->sslCtx);
    self->connRef.get_conn = sub_1001C549C;
    self->connRef.user_data = self;
    sub_10035F014(self->ssl, 0, &self->connRef);
    sub_10035B860(self->ssl);
    v57 = 51;
    v56 = 26626;
    sub_10035E7D0(self->ssl, &v56, 3);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
    v11 = -[DLWServer allowInsecure](v10, "allowInsecure");
    objc_release(v10);
    if ( v11 )
      SSL_set_verify_enabled((__int64)self->ssl, 0);
    if ( -[DLWXHTTP3Socket downloadSide](self, "downloadSide")
      && (v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config")),
          v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v12, "downloadServerName")),
          v14 = -[NSString length](v13, "length"),
          objc_release(v13),
          objc_release(v12),
          v14) )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v15, "downloadServerName"));
      if ( -[NSString caseInsensitiveCompare:](v16, "caseInsensitiveCompare:", CFSTR("off")) == NSOrderedSame )
      {
LABEL_21:
        objc_release(v16);
        objc_release(v15);
        goto LABEL_22;
      }
      v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v17, "downloadServerName"));
      v19 = -[NSString caseInsensitiveCompare:](v18, "caseInsensitiveCompare:", CFSTR("nosni"));
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
      objc_release(v15);
      if ( v19 == NSOrderedSame )
      {
LABEL_22:
        sub_10035F2CC(self->ssl, -[DLWXHTTP3Socket quicVersion](self, "quicVersion") != 1);
        v29 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
        v30 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](v29, "xmux"));
        v31 = -[DLWXHTTPXmuxConfig hKeepAlivePeriod](v30, "hKeepAlivePeriod");
        objc_release(v30);
        objc_release(v29);
        if ( v31 >= 5 )
          v32 = v31;
        else
          v32 = 30;
        v60 = 8;
        arc4random_buf(&v61, 8u);
        v58 = 8;
        arc4random_buf(&v59, 8u);
        v33 = ngtcp2_settings_default_versioned(4, v48);
        v50 = ngtcp2_system_timestamp(v33);
        v49 = 1;
        v51 = 0;
        v52 = 1200;
        v53 = 2000000000;
        v54 = 1;
        v55 = xmmword_10055F0D0;
        ngtcp2_transport_params_default_versioned(1, v62);
        v63 = vdupq_n_s64(0x20000u);
        v64 = v63;
        v65 = xmmword_10055F0E0;
        v67 = 7;
        v66 = 2000000000 * v32;
        v47 = 0;
        v45 = 0u;
        v46 = 0u;
        v34 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
        v35 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket localAddress](v34, "localAddress"));
        v36 = -[NSData bytes](objc_retainAutorelease(v35), "bytes");
        objc_release(v35);
        objc_release(v34);
        v37 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
        v38 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket remoteAddress](v37, "remoteAddress"));
        v39 = -[NSData bytes](objc_retainAutorelease(v38), "bytes");
        objc_release(v38);
        objc_release(v37);
        ngtcp2_addr_init(&v45, v36, *v36);
        ngtcp2_addr_init(&v46, v39, *v39);
        memcpy(__dst, &off_10071DB70, sizeof(__dst));
        v40 = ngtcp2_conn_client_new_versioned(
                &self->conn,
                &v60,
                &v58,
                &v45,
                -[DLWXHTTP3Socket quicVersion](self, "quicVersion"),
                5,
                __dst,
                4,
                v48,
                1,
                v62,
                0,
                self);
        v28 = (_DWORD)v40 == 0;
        if ( (_DWORD)v40 )
        {
          if ( byte_100804E10 == 1 )
          {
            v41 = v40;
            v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](
              v42,
              "log:format:",
              3,
              CFSTR("xhttp h3 ngtcp2_conn_client_new: %s"),
              ngtcp2_strerror(v41));
            objc_release(v42);
          }
        }
        else
        {
          ngtcp2_conn_set_tls_native_handle(self->conn, self->ssl);
          ngtcp2_conn_set_keep_alive_timeout(self->conn, 1000000000 * v32);
        }
        return v28;
      }
      ssl = self->ssl;
      v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v15, "downloadServerName"));
    }
    else
    {
      v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v22, "peer"));
      v24 = -[NSString length](v23, "length");
      objc_release(v23);
      objc_release(v22);
      ssl = self->ssl;
      v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
      v15 = (DLWXHTTPConfig *)v25;
      if ( v24 )
        v21 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v25, "peer"));
      else
        v21 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v25, "host"));
    }
    v16 = v21;
    SSL_set_tlsext_idna_sni((__int64)ssl, v21);
    goto LABEL_21;
  }
  if ( byte_100804E10 == 1 )
  {
    v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v26,
      "log:format:",
      3,
      CFSTR("xhttp h3 session <%@> newQUICContextWithTLSProfile failed"),
      v27);
    objc_release(v27);
    objc_release(v26);
  }
  return 0;
}
