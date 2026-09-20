// -[DLWHysteriaSession setupQuicConnection] @ 0x10019c038 size=0x9bc
bool __cdecl -[DLWHysteriaSession setupQuicConnection](DLWHysteriaSession *self, SEL a2)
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
  bool v22; // w23
  ssl_st *v23; // x0
  __int64 v24; // x2
  DLWServer *v25; // x20
  DLWServer *v26; // x21
  NSString *v27; // x22
  NSUInteger v28; // x23
  DLWServer *v29; // x20
  NSString *v30; // x21
  NSUInteger v31; // x22
  ssl_st *v32; // x21
  DLWServer *v33; // x0
  DLWServer *v34; // x20
  NSString *v35; // x0
  NSString *v36; // x22
  DLWServer *v37; // x21
  NSString *v38; // x22
  NSUInteger v39; // x20
  DLWServer *v40; // x0
  DLWServer *v41; // x23
  NSString *v42; // x0
  NSString *v43; // x20
  DLWServer *v44; // x22
  id v45; // x21
  DLWServer *v46; // x23
  id v47; // x20
  DLWServer *v48; // x23
  NSString *v49; // x24
  int v50; // w25
  int v51; // w22
  __int64 v52; // x0
  __int64 mtu; // x8
  NSString *v54; // x23
  unsigned int v55; // w24
  DLWLogger *v56; // x23
  NSString *v57; // x24
  NSString *v58; // x25
  DLWLogger *v59; // x23
  NSString *v60; // x24
  NSString *v61; // x25
  NSString *v62; // x23
  __int64 v63; // x10
  DLWDispatchUDPSocket *v64; // x23
  NSData *v65; // x24
  unsigned __int8 *v66; // x25
  DLWDispatchUDPSocket *v67; // x23
  NSData *v68; // x24
  unsigned __int8 *v69; // x26
  __int64 v70; // x0
  NSString *v71; // x20
  __int64 v72; // x24
  DLWLogger *v73; // x25
  NSString *v74; // x19
  __int128 v76; // [xsp+0h] [xbp-4C0h]
  __int128 v77; // [xsp+10h] [xbp-4B0h]
  __int128 v78; // [xsp+20h] [xbp-4A0h]
  __int128 v79; // [xsp+30h] [xbp-490h]
  id v80; // [xsp+30h] [xbp-490h]
  NSString *v81; // [xsp+38h] [xbp-488h]
  __int128 v82; // [xsp+40h] [xbp-480h] BYREF
  __int128 v83; // [xsp+50h] [xbp-470h] BYREF
  __int128 v84; // [xsp+60h] [xbp-460h]
  __int128 v85; // [xsp+70h] [xbp-450h] BYREF
  __int64 v86; // [xsp+80h] [xbp-440h]
  __int64 v87; // [xsp+88h] [xbp-438h]
  __int64 v88; // [xsp+90h] [xbp-430h]
  __int64 v89; // [xsp+98h] [xbp-428h]
  __int64 v90; // [xsp+A0h] [xbp-420h]
  __int64 v91; // [xsp+A8h] [xbp-418h]
  __int64 v92; // [xsp+B0h] [xbp-410h]
  __int64 v93; // [xsp+B8h] [xbp-408h]
  __int128 v94; // [xsp+C0h] [xbp-400h]
  __int64 v95; // [xsp+D0h] [xbp-3F0h]
  __int64 v96; // [xsp+D8h] [xbp-3E8h]
  __int64 v97; // [xsp+E0h] [xbp-3E0h]
  __int64 v98; // [xsp+E8h] [xbp-3D8h]
  __int64 v99; // [xsp+F0h] [xbp-3D0h]
  __int64 v100; // [xsp+F8h] [xbp-3C8h]
  __int64 v101; // [xsp+100h] [xbp-3C0h]
  __int128 v102; // [xsp+128h] [xbp-398h]
  __int64 v103; // [xsp+140h] [xbp-380h]
  _QWORD __dst[47]; // [xsp+150h] [xbp-370h] BYREF
  __int64 v105; // [xsp+2C8h] [xbp-1F8h] BYREF
  __int64 v106; // [xsp+2D0h] [xbp-1F0h] BYREF
  __int64 v107; // [xsp+2E8h] [xbp-1D8h] BYREF
  __int64 v108; // [xsp+2F0h] [xbp-1D0h] BYREF
  _BYTE v109[17]; // [xsp+308h] [xbp-1B8h] BYREF
  int64x2_t v110; // [xsp+3C8h] [xbp-F8h]
  __int128 v111; // [xsp+3D8h] [xbp-E8h]
  __int128 v112; // [xsp+3E8h] [xbp-D8h]
  __int64 v113; // [xsp+3F8h] [xbp-C8h]
  __int64 v114; // [xsp+400h] [xbp-C0h]
  __int64 v115; // [xsp+408h] [xbp-B8h]
  __int64 v116; // [xsp+410h] [xbp-B0h]
  __int128 v117; // [xsp+418h] [xbp-A8h]
  char v118; // [xsp+43Eh] [xbp-82h]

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
    sub_10035E16C(sslCtx, 1, sub_10019C9F4);
    if ( (unsigned int)ngtcp2_crypto_boringssl_configure_client_context(self->sslCtx) && byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      *(_QWORD *)&v76 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("hysteria session <%@> ngtcp2_crypto_openssl_configure_client_context failed"));
      objc_release((id)v76);
      objc_release(v7);
    }
    self->ssl = (ssl_st *)sub_10035A968(self->sslCtx);
    self->connRef.get_conn = sub_10019CA98;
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
        v76,
        v77,
        v78,
        v79,
        v82,
        v83,
        v84,
        v85,
        v86,
        v87,
        v88,
        v89,
        v90,
        v91,
        v92,
        v93,
        v94,
        *((__int64 *)&v94 + 1),
        v95,
        v96,
        v97,
        v98,
        v99,
        v100,
        v101);
      objc_release(v13);
      objc_release(v12);
    }
    else
    {
      if ( (self->flags & 0x400) != 0 )
      {
        BYTE2(__dst[0]) = 51;
        LOWORD(__dst[0]) = 26626;
        v23 = self->ssl;
        v24 = 3;
      }
      else
      {
        LOBYTE(__dst[1]) = 97;
        __dst[0] = *(_QWORD *)"\bhysteria";
        v23 = self->ssl;
        v24 = 9;
      }
      sub_10035E7D0(v23, __dst, v24);
    }
    v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    if ( -[DLWServer allowInsecure](v25, "allowInsecure") )
    {
      v26 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWServer hpkp](v26, "hpkp"));
      v28 = -[NSString length](v27, "length");
      objc_release(v27);
      objc_release(v26);
      objc_release(v25);
      if ( !v28 )
        SSL_set_verify_enabled((__int64)self->ssl, 0);
    }
    else
    {
      objc_release(v25);
    }
    v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v30 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v29, "peer"));
    v31 = -[NSString length](v30, "length");
    objc_release(v30);
    objc_release(v29);
    v32 = self->ssl;
    v33 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v34 = v33;
    if ( v31 )
      v35 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v33, "peer"));
    else
      v35 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v33, "host"));
    v36 = v35;
    SSL_set_tlsext_idna_sni((__int64)v32, v35);
    objc_release(v36);
    objc_release(v34);
    v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v38 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v37, "peer"));
    v39 = -[NSString length](v38, "length");
    v40 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v41 = v40;
    if ( v39 )
      v42 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v40, "peer"));
    else
      v42 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v40, "host"));
    v43 = v42;
    objc_release(v41);
    objc_release(v38);
    objc_release(v37);
    v44 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v45 = objc_retainAutoreleasedReturnValue(-[DLWServer preparedECHConfigForPeer:](v44, "preparedECHConfigForPeer:", v43));
    objc_release(v44);
    if ( objc_msgSend(v45, "length") )
    {
      sub_100322B98(self->ssl, 1);
      sub_100322C08(self->ssl, objc_msgSend(objc_retainAutorelease(v45), "bytes"), objc_msgSend(v45, "length"));
    }
    v81 = v43;
    v46 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v47 = objc_retainAutoreleasedReturnValue(-[DLWServer certs](v46, "certs"));
    objc_release(v46);
    if ( objc_msgSend(v47, "count") )
      SSL_set_certificates((__int64)self->ssl, v47);
    v80 = v47;
    sub_10035F2CC(self->ssl, -[DLWHysteriaSession quicVersion](self, "quicVersion") != 1);
    v48 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v49 = objc_retainAutoreleasedReturnValue(-[DLWServer keepalive](v48, "keepalive"));
    v50 = -[NSString intValue](v49, "intValue");
    objc_release(v49);
    objc_release(v48);
    if ( v50 >= 5 )
      v51 = v50;
    else
      v51 = 30;
    v107 = 8;
    arc4random_buf(&v108, 8u);
    v105 = 8;
    arc4random_buf(&v106, 8u);
    ngtcp2_settings_default_versioned(4, &v85);
    v52 = ngtcp2_transport_params_default_versioned(1, v109);
    v86 = ngtcp2_system_timestamp(v52);
    mtu = self->mtu;
    v88 = 0;
    v89 = mtu;
    v102 = xmmword_10055F0D0;
    v54 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession upmbps](self, "upmbps"));
    v55 = -[NSString isEqualToString:](v54, "isEqualToString:", CFSTR("auto"));
    objc_release(v54);
    if ( v55 )
    {
      if ( byte_100804E10 )
      {
        v56 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v57 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        v58 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession upmbps](self, "upmbps"));
        -[DLWLogger log:format:](v56, "log:format:", 3, CFSTR("hysteria session <%@> bbr upmbps => %@"), v57, v58);
        objc_release(v58);
        objc_release(v57);
        objc_release(v56);
      }
      DWORD2(v85) = 4;
    }
    else
    {
      if ( byte_100804E10 )
      {
        v59 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v60 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        v61 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession upmbps](self, "upmbps"));
        -[DLWLogger log:format:](v59, "log:format:", 3, CFSTR("hysteria session <%@> brutal upmbps => %@"), v60, v61);
        objc_release(v61);
        objc_release(v60);
        objc_release(v59);
      }
      DWORD2(v85) = 3;
      v62 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession upmbps](self, "upmbps"));
      v103 = -[NSString longLongValue](v62, "longLongValue");
      objc_release(v62);
    }
    v94 = xmmword_10055FE80;
    v110 = vdupq_n_s64(0x800000u);
    v111 = xmmword_10055FE90;
    v118 = 1;
    v112 = xmmword_10055FEA0;
    v63 = self->mtu;
    v113 = 2000000000LL * v51;
    v114 = v63;
    v115 = 4;
    v116 = 3;
    v117 = xmmword_10055FEB0;
    *(_QWORD *)&v84 = 0;
    v82 = 0u;
    v83 = 0u;
    v64 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    v65 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket localAddress](v64, "localAddress"));
    v66 = -[NSData bytes](objc_retainAutorelease(v65), "bytes");
    objc_release(v65);
    objc_release(v64);
    v67 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    v68 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket remoteAddress](v67, "remoteAddress"));
    v69 = -[NSData bytes](objc_retainAutorelease(v68), "bytes");
    objc_release(v68);
    objc_release(v67);
    ngtcp2_addr_init(&v82, v66, *v66);
    ngtcp2_addr_init(&v83, v69, *v69);
    memcpy(__dst, &off_10071D568, sizeof(__dst));
    v70 = ngtcp2_conn_client_new_versioned(
            &self->conn,
            &v107,
            &v105,
            &v82,
            -[DLWHysteriaSession quicVersion](self, "quicVersion"),
            5,
            __dst,
            4,
            &v85,
            1,
            v109,
            0,
            self);
    v22 = (_DWORD)v70 == 0;
    if ( (_DWORD)v70 )
    {
      v71 = v81;
      if ( byte_100804E10 == 1 )
      {
        v72 = v70;
        v73 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v74 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v73,
          "log:format:",
          3,
          CFSTR("hysteria session <%@> ngtcp2_conn_client_new: %s"),
          v74,
          ngtcp2_strerror(v72));
        objc_release(v74);
        objc_release(v73);
      }
    }
    else
    {
      ngtcp2_conn_set_tls_native_handle(self->conn, self->ssl);
      ngtcp2_conn_set_keep_alive_timeout(self->conn, 1000000000LL * v51);
      v71 = v81;
    }
    objc_release(v80);
    objc_release(v45);
    objc_release(v71);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v20,
        "log:format:",
        3,
        CFSTR("hysteria session <%@> newQUICContextWithTLSProfile failed"),
        v21);
      objc_release(v21);
      objc_release(v20);
    }
    return 0;
  }
  return v22;
}