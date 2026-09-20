// -[DLWTUICSession setupQuicConnection] @ 0x1000958bc size=0x94c
bool __cdecl -[DLWTUICSession setupQuicConnection](DLWTUICSession *self, SEL a2)
{
  GCDSSLSessionCache *v3; // x20
  DLWServer *v4; // x21
  NSString *v5; // x22
  ssl_ctx_st *sslCtx; // x0
  DLWLogger *v7; // x20
  DLWServer *v8; // x20
  NSString *v9; // x21
  NSUInteger v10; // x22
  ssl_st *ssl; // x20
  DLWServer *v12; // x21
  id v13; // x22
  __int64 v14; // x2
  __int64 v15; // x3
  __int64 v16; // x4
  __int64 v17; // x5
  __int64 v18; // x6
  __int64 v19; // x7
  DLWLogger *v20; // x20
  NSString *v21; // x19
  bool v22; // w24
  DLWServer *v23; // x20
  DLWServer *v24; // x21
  NSString *v25; // x22
  NSUInteger v26; // x23
  DLWServer *v27; // x20
  NSString *v28; // x21
  NSUInteger v29; // x22
  ssl_st *v30; // x21
  DLWServer *v31; // x0
  DLWServer *v32; // x20
  NSString *v33; // x0
  NSString *v34; // x22
  DLWServer *v35; // x21
  NSString *v36; // x22
  NSUInteger v37; // x20
  DLWServer *v38; // x0
  DLWServer *v39; // x23
  NSString *v40; // x0
  NSString *v41; // x20
  DLWServer *v42; // x22
  id v43; // x21
  DLWServer *v44; // x23
  id v45; // x20
  DLWServer *v46; // x23
  NSString *v47; // x24
  int v48; // w25
  __int64 v49; // x0
  DLWServer *v50; // x24
  NSString *v51; // x23
  void *v52; // x22
  int v53; // w8
  DLWDispatchUDPSocket *v54; // x24
  int v55; // w21
  NSData *v56; // x25
  unsigned __int8 *v57; // x26
  DLWDispatchUDPSocket *v58; // x24
  NSData *v59; // x25
  unsigned __int8 *v60; // x27
  __int64 v61; // x0
  void *v62; // x20
  __int64 v63; // x26
  DLWLogger *v64; // x25
  NSString *v65; // x19
  DLWServer *v66; // x25
  unsigned int v67; // w26
  __int128 v69; // [xsp+0h] [xbp-4C0h]
  __int64 v70; // [xsp+8h] [xbp-4B8h]
  __int128 v71; // [xsp+10h] [xbp-4B0h]
  __int128 v72; // [xsp+20h] [xbp-4A0h]
  id v73; // [xsp+28h] [xbp-498h]
  _BYTE v74[384]; // [xsp+30h] [xbp-490h] BYREF
  __int128 v75; // [xsp+1B0h] [xbp-310h] BYREF
  __int128 v76; // [xsp+1C0h] [xbp-300h] BYREF
  __int64 v77; // [xsp+1D0h] [xbp-2F0h]
  char v78[8]; // [xsp+1E0h] [xbp-2E0h] BYREF
  int v79; // [xsp+1E8h] [xbp-2D8h]
  __int64 v80; // [xsp+1F0h] [xbp-2D0h]
  __int64 v81; // [xsp+200h] [xbp-2C0h]
  __int64 v82; // [xsp+208h] [xbp-2B8h]
  __int128 v83; // [xsp+230h] [xbp-290h]
  __int128 v84; // [xsp+298h] [xbp-228h]
  __int64 v85; // [xsp+2C0h] [xbp-200h] BYREF
  __int64 v86; // [xsp+2C8h] [xbp-1F8h] BYREF
  __int64 v87; // [xsp+2E0h] [xbp-1E0h] BYREF
  __int64 v88; // [xsp+2E8h] [xbp-1D8h] BYREF
  _BYTE v89[192]; // [xsp+300h] [xbp-1C0h] BYREF
  int64x2_t v90; // [xsp+3C0h] [xbp-100h]
  __int128 v91; // [xsp+3D0h] [xbp-F0h]
  int64x2_t v92; // [xsp+3E0h] [xbp-E0h]
  __int64 v93; // [xsp+3F0h] [xbp-D0h]
  __int64 v94; // [xsp+3F8h] [xbp-C8h]
  __int64 v95; // [xsp+400h] [xbp-C0h]
  __int64 v96; // [xsp+418h] [xbp-A8h]
  char v97; // [xsp+436h] [xbp-8Ah]

  v3 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer tlsProfile](v4, "tlsProfile"));
  self->sslCtx = -[GCDSSLSessionCache newQUICContextWithTLSProfile:](v3, "newQUICContextWithTLSProfile:", v5);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  sslCtx = self->sslCtx;
  if ( sslCtx )
  {
    sub_10035E16C(sslCtx, 1, sub_100096208);
    if ( (unsigned int)ngtcp2_crypto_boringssl_configure_client_context(self->sslCtx) && byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      *(_QWORD *)&v69 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("tuic session <%@> ngtcp2_crypto_openssl_configure_client_context failed"));
      objc_release((id)v69);
      objc_release(v7);
    }
    self->ssl = (ssl_st *)sub_10035A968(self->sslCtx);
    self->connRef.get_conn = sub_10009657C;
    self->connRef.user_data = self;
    sub_10035F014(self->ssl, 0, &self->connRef);
    sub_10035B860(self->ssl);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer alpn](v8, "alpn"));
    v10 = -[NSString length](v9, "length");
    objc_release(v9);
    objc_release(v8);
    if ( v10 )
    {
      ssl = self->ssl;
      v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWServer alpns](v12, "alpns"));
      SSL_set_alpn_protos_array(
        (__int64)ssl,
        v13,
        v14,
        v15,
        v16,
        v17,
        v18,
        v19,
        v69,
        v71,
        v72,
        *(__int128 *)v74,
        *(__int128 *)&v74[16],
        *(__int128 *)&v74[32],
        *(__int128 *)&v74[48],
        *(__int128 *)&v74[64],
        *(__int64 *)&v74[80],
        *(__int64 *)&v74[88],
        *(__int64 *)&v74[96],
        *(__int64 *)&v74[104],
        *(__int64 *)&v74[112],
        *(__int64 *)&v74[120],
        *(__int64 *)&v74[128],
        *(__int64 *)&v74[136],
        *(__int64 *)&v74[144],
        *(__int64 *)&v74[152],
        *(__int64 *)&v74[160],
        *(__int64 *)&v74[168],
        *(__int64 *)&v74[176],
        *(__int64 *)&v74[184],
        *(__int64 *)&v74[192],
        *(__int64 *)&v74[200],
        *(__int64 *)&v74[208]);
      objc_release(v13);
      objc_release(v12);
    }
    else
    {
      v74[10] = 51;
      *(_WORD *)&v74[8] = 26626;
      sub_10035E7D0(self->ssl, &v74[8], 3);
    }
    v23 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    if ( -[DLWServer allowInsecure](v23, "allowInsecure") )
    {
      v24 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWServer hpkp](v24, "hpkp"));
      v26 = -[NSString length](v25, "length");
      objc_release(v25);
      objc_release(v24);
      objc_release(v23);
      if ( !v26 )
        SSL_set_verify_enabled((__int64)self->ssl, 0);
    }
    else
    {
      objc_release(v23);
    }
    v27 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v28 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v27, "peer"));
    v29 = -[NSString length](v28, "length");
    objc_release(v28);
    objc_release(v27);
    v30 = self->ssl;
    v31 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v32 = v31;
    if ( v29 )
      v33 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v31, "peer"));
    else
      v33 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v31, "host"));
    v34 = v33;
    SSL_set_tlsext_idna_sni((__int64)v30, v33);
    objc_release(v34);
    objc_release(v32);
    v35 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v36 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v35, "peer"));
    v37 = -[NSString length](v36, "length");
    v38 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v39 = v38;
    if ( v37 )
      v40 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v38, "peer"));
    else
      v40 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v38, "host"));
    v41 = v40;
    objc_release(v39);
    objc_release(v36);
    objc_release(v35);
    v42 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v43 = objc_retainAutoreleasedReturnValue(-[DLWServer preparedECHConfigForPeer:](v42, "preparedECHConfigForPeer:", v41));
    objc_release(v42);
    if ( objc_msgSend(v43, "length") )
    {
      sub_100322B98(self->ssl, 1);
      sub_100322C08(self->ssl, objc_msgSend(objc_retainAutorelease(v43), "bytes"), objc_msgSend(v43, "length"));
    }
    *(_QWORD *)v74 = v41;
    v44 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v45 = objc_retainAutoreleasedReturnValue(-[DLWServer certs](v44, "certs"));
    objc_release(v44);
    if ( objc_msgSend(v45, "count") )
      SSL_set_certificates((__int64)self->ssl, v45);
    v73 = v45;
    sub_10035F2CC(self->ssl, -[DLWTUICSession quicVersion](self, "quicVersion") != 1);
    v46 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v47 = objc_retainAutoreleasedReturnValue(-[DLWServer keepalive](v46, "keepalive"));
    v48 = -[NSString intValue](v47, "intValue");
    objc_release(v47);
    objc_release(v46);
    if ( v48 < 5 )
      v48 = 30;
    v87 = 12;
    arc4random_buf(&v88, 0xCu);
    v85 = 12;
    arc4random_buf(&v86, 0xCu);
    v49 = ngtcp2_settings_default_versioned(4, v78);
    v80 = ngtcp2_system_timestamp(v49);
    v81 = 0;
    v82 = 1200;
    v84 = xmmword_10055F0D0;
    v50 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v51 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](v50, "proto"));
    objc_release(v50);
    if ( -[NSString caseInsensitiveCompare:](v51, "caseInsensitiveCompare:", CFSTR("reno")) )
    {
      v52 = v43;
      if ( -[NSString caseInsensitiveCompare:](v51, "caseInsensitiveCompare:", CFSTR("cubic")) )
        v53 = 2;
      else
        v53 = 1;
      v79 = v53;
    }
    else
    {
      v52 = v43;
      v79 = 0;
    }
    v83 = xmmword_10055F140;
    ngtcp2_transport_params_default_versioned(1, v89);
    v90 = vdupq_n_s64(0x20000u);
    v91 = xmmword_10055F150;
    v92 = vdupq_n_s64(0x64u);
    v97 = 1;
    v93 = 2000000000LL * v48;
    v94 = 1200;
    v95 = 7;
    v96 = 1200;
    v77 = 0;
    v75 = 0u;
    v76 = 0u;
    v54 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
    v55 = v48;
    v56 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket localAddress](v54, "localAddress"));
    v57 = -[NSData bytes](objc_retainAutorelease(v56), "bytes");
    objc_release(v56);
    objc_release(v54);
    v58 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
    v59 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket remoteAddress](v58, "remoteAddress"));
    v60 = -[NSData bytes](objc_retainAutorelease(v59), "bytes");
    objc_release(v59);
    objc_release(v58);
    ngtcp2_addr_init(&v75, v57, *v57);
    ngtcp2_addr_init(&v76, v60, *v60);
    memcpy(&v74[8], &off_10071A428, 0x178u);
    v61 = ngtcp2_conn_client_new_versioned(
            &self->conn,
            &v87,
            &v85,
            &v75,
            -[DLWTUICSession quicVersion](self, "quicVersion"),
            5,
            &v74[8],
            4,
            v78,
            1,
            v89,
            0,
            self);
    v22 = (_DWORD)v61 == 0;
    if ( (_DWORD)v61 )
    {
      v62 = *(void **)v74;
      if ( byte_100804E10 != 1 )
      {
LABEL_43:
        objc_release(v51);
        objc_release(v73);
        objc_release(v52);
        objc_release(v62);
        return v22;
      }
      v63 = v61;
      v64 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v65 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v64,
        "log:format:",
        3,
        CFSTR("tuic session <%@> ngtcp2_conn_client_new: %s"),
        v65,
        ngtcp2_strerror(v63));
    }
    else
    {
      ngtcp2_conn_set_tls_native_handle(self->conn, self->ssl);
      ngtcp2_conn_set_keep_alive_timeout(self->conn, 1000000000LL * v55);
      v62 = *(void **)v74;
      if ( !-[DLWTUICSession version](self, "version") )
        goto LABEL_43;
      v66 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v67 = -[DLWServer udp](v66, "udp");
      objc_release(v66);
      if ( v67 == 2 )
      {
        if ( !byte_100804E10 )
          goto LABEL_43;
        v64 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v65 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v64, "log:format:", 3, CFSTR("tuic session <%@> udp relay mode => quic"), v65, v70);
      }
      else
      {
        if ( !byte_100804E10 )
          goto LABEL_43;
        v64 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v65 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v64, "log:format:", 3, CFSTR("tuic session <%@> udp relay mode => native"), v65, v70);
      }
    }
    objc_release(v65);
    objc_release(v64);
    goto LABEL_43;
  }
  if ( byte_100804E10 == 1 )
  {
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("tuic session <%@> newQUICContextWithTLSProfile failed"), v21);
    objc_release(v21);
    objc_release(v20);
  }
  return 0;
}