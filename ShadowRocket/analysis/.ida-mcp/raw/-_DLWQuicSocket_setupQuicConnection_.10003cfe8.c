// -[DLWQuicSocket setupQuicConnection] @ 0x10003cfe8
bool __cdecl -[DLWQuicSocket setupQuicConnection](DLWQuicSocket *self, SEL a2)
{
  OS_dispatch_source *quicTimer; // x0
  OS_dispatch_source *v4; // x0
  ngtcp2_conn *conn; // x0
  ssl_st *ssl; // x0
  ssl_ctx_st *sslCtx; // x0
  NSData *v8; // x19
  NSData *v9; // x20
  GCDAsyncReadPacket *currentRead; // x23
  __int64 v11; // x0
  NSMutableData *buffer; // x0
  DLWQuicSocketDelegate *v13; // x23
  char v14; // w24
  DLWQuicSocketDelegate *v15; // x24
  NSMutableData *v16; // x23
  void *v17; // x24
  GCDSSLSessionCache *v18; // x25
  ssl_ctx_st *v19; // x0
  DLWLogger *v20; // x25
  ssl_st *v21; // x0
  void *v22; // x25
  DLWQuicSocket *v23; // x0
  NSString *v24; // x2
  DLWLogger *v25; // x21
  bool v26; // w22
  NSString *v27; // x0
  NSString *peerId; // x8
  void *v29; // x26
  void *v30; // x25
  __int64 v31; // x2
  __int64 v32; // x3
  __int64 v33; // x4
  __int64 v34; // x5
  __int64 v35; // x6
  __int64 v36; // x7
  void *v37; // x26
  void *v38; // x25
  __int64 v39; // x0
  void *v40; // x27
  void *v41; // x26
  __int64 v42; // x0
  void *v43; // x25
  DLWMkcpObfs *v44; // x0
  DLWMkcpObfs *obfs; // x8
  __int64 v46; // x0
  __int64 v47; // x0
  __int64 v48; // x26
  DLWLogger *v49; // x21
  __int128 v51; // [xsp+0h] [xbp-480h]
  __int128 v52; // [xsp+10h] [xbp-470h]
  __int128 v53; // [xsp+20h] [xbp-460h]
  _BYTE __dst[376]; // [xsp+30h] [xbp-450h] BYREF
  _BYTE v55[8]; // [xsp+1A8h] [xbp-2D8h] BYREF
  int v56; // [xsp+1B0h] [xbp-2D0h]
  __int64 v57; // [xsp+1B8h] [xbp-2C8h]
  __int64 v58; // [xsp+1C8h] [xbp-2B8h]
  __int64 v59; // [xsp+1D0h] [xbp-2B0h]
  __int64 v60; // [xsp+288h] [xbp-1F8h] BYREF
  __int64 v61; // [xsp+290h] [xbp-1F0h] BYREF
  __int64 v62; // [xsp+2A8h] [xbp-1D8h] BYREF
  __int64 v63; // [xsp+2B0h] [xbp-1D0h] BYREF
  _BYTE v64[192]; // [xsp+2C8h] [xbp-1B8h] BYREF
  int64x2_t v65; // [xsp+388h] [xbp-F8h]
  int64x2_t v66; // [xsp+398h] [xbp-E8h]
  __int128 v67; // [xsp+3A8h] [xbp-D8h]
  __int64 v68; // [xsp+3B8h] [xbp-C8h]
  __int64 v69; // [xsp+3C8h] [xbp-B8h]
  char v70; // [xsp+3FEh] [xbp-82h]

  quicTimer = self->quicTimer;
  if ( quicTimer )
  {
    dispatch_source_set_event_handler((dispatch_source_t)quicTimer, 0);
    dispatch_source_cancel((dispatch_source_t)self->quicTimer);
    v4 = self->quicTimer;
    self->quicTimer = 0;
    objc_release(v4);
  }
  conn = self->conn;
  if ( conn )
  {
    ngtcp2_conn_del(conn);
    self->conn = 0;
  }
  ssl = self->ssl;
  if ( ssl )
  {
    sub_10035B800(ssl);
    self->ssl = 0;
  }
  sslCtx = self->sslCtx;
  if ( sslCtx )
  {
    sub_10035A4A0(sslCtx, a2);
    self->sslCtx = 0;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket localAddress](self, "localAddress"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket connectedAddress](self, "connectedAddress"));
  sub_10003D780(
    (_DWORD)self + 248,
    (int)-[NSData bytes](objc_retainAutorelease(v8), "bytes"),
    -[NSData length](v8, "length"));
  sub_10003D780(
    (_DWORD)self + 264,
    (int)-[NSData bytes](objc_retainAutorelease(v9), "bytes"),
    -[NSData length](v9, "length"));
  currentRead = self->currentRead;
  v11 = objc_opt_class(&OBJC_CLASS___GCDAsyncSpecialPacket);
  if ( (objc_opt_isKindOfClass(currentRead, v11) & 1) != 0 )
  {
    buffer = self->currentRead->buffer;
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket delegate](self, "delegate"));
    v14 = objc_opt_respondsToSelector(v13, "tlsSettingsForQuicSocket:");
    objc_release(v13);
    if ( (v14 & 1) != 0 )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket delegate](self, "delegate"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocketDelegate tlsSettingsForQuicSocket:](v15, "tlsSettingsForQuicSocket:", self));
      objc_release(v15);
      goto LABEL_15;
    }
    buffer = (NSMutableData *)__NSDictionary0__;
  }
  v16 = objc_retain(buffer);
LABEL_15:
  v17 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", CFSTR("GCDAsyncSocketTLSProfile")));
  self->streamId = -1;
  v18 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  self->sslCtx = -[GCDSSLSessionCache newQUICContextWithTLSProfile:](v18, "newQUICContextWithTLSProfile:", v17);
  objc_release(v18);
  v19 = self->sslCtx;
  if ( v19 )
  {
    sub_10035E16C(v19, 1, sub_10003D7D4);
    if ( (unsigned int)ngtcp2_crypto_boringssl_configure_client_context(self->sslCtx) && byte_100804E10 == 1 )
    {
      v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("ngtcp2_crypto_openssl_configure_client_context failed"));
      objc_release(v20);
    }
    v21 = (ssl_st *)sub_10035A968(self->sslCtx);
    self->ssl = v21;
    self->connRef.user_data = self;
    self->connRef.get_conn = sub_10003D83C;
    sub_10035F014(v21, 0, &self->connRef);
    sub_10035B860(self->ssl);
    v22 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", kCFStreamSSLPeerName));
    if ( v22 )
    {
      objc_storeStrong((id *)&self->peerId, v22);
      SSL_set_tlsext_idna_sni((__int64)self->ssl, v22);
      v23 = self;
      v24 = (NSString *)v22;
    }
    else
    {
      v27 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v9, "base64EncodedStringWithOptions:", 0));
      peerId = self->peerId;
      self->peerId = v27;
      objc_release(peerId);
      v24 = self->peerId;
      v23 = self;
    }
    self->quicVersion = -[DLWQuicSocket quicVersionWithHost:](v23, "quicVersionWithHost:", v24);
    v29 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", CFSTR("GCDAsyncSocketSSLAllowInsecure")));
    objc_release(v22);
    if ( v29 && (unsigned int)objc_msgSend(v29, "boolValue") )
      SSL_set_verify_enabled((__int64)self->ssl, 0);
    v30 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", CFSTR("GCDAsyncSocketSSLALPNProtocols")));
    objc_release(v29);
    if ( v30 && objc_msgSend(v30, "count") )
      SSL_set_alpn_protos_array(
        (__int64)self->ssl,
        v30,
        v31,
        v32,
        v33,
        v34,
        v35,
        v36,
        v51,
        v52,
        v53,
        *(__int128 *)__dst,
        *(__int128 *)&__dst[16],
        *(__int128 *)&__dst[32],
        *(__int128 *)&__dst[48],
        *(__int128 *)&__dst[64],
        *(__int64 *)&__dst[80],
        *(__int64 *)&__dst[88],
        *(__int64 *)&__dst[96],
        *(__int64 *)&__dst[104],
        *(__int64 *)&__dst[112],
        *(__int64 *)&__dst[120],
        *(__int64 *)&__dst[128],
        *(__int64 *)&__dst[136],
        *(__int64 *)&__dst[144],
        *(__int64 *)&__dst[152],
        *(__int64 *)&__dst[160],
        *(__int64 *)&__dst[168],
        *(__int64 *)&__dst[176],
        *(__int64 *)&__dst[184],
        *(__int64 *)&__dst[192],
        *(__int64 *)&__dst[200],
        *(__int64 *)&__dst[208]);
    else
      sub_10035E7D0(self->ssl, "\x05hq-29\x02h2", 9);
    v37 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", CFSTR("GCDAsyncSocketQuicVersion")));
    objc_release(v30);
    if ( v37 )
      self->quicVersion = (unsigned int)objc_msgSend(v37, "unsignedIntValue");
    v38 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", CFSTR("GCDAsyncSocketSSLECHConfig")));
    objc_release(v37);
    if ( v38 )
    {
      v39 = objc_opt_class(&OBJC_CLASS___NSData);
      if ( (objc_opt_isKindOfClass(v38, v39) & 1) != 0 )
      {
        if ( objc_msgSend(v38, "length") )
        {
          sub_100322B98(self->ssl, 1);
          sub_100322C08(self->ssl, objc_msgSend(objc_retainAutorelease(v38), "bytes"), objc_msgSend(v38, "length"));
        }
      }
    }
    v40 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", kCFStreamSSLCertificates));
    objc_release(v38);
    if ( objc_msgSend(v40, "count") )
      SSL_set_certificates((__int64)self->ssl, v40);
    v41 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v16, "objectForKey:", CFSTR("GCDAsyncSocketSSLPinSHA256")));
    objc_release(v40);
    v42 = objc_opt_class(&OBJC_CLASS___NSData);
    if ( (objc_opt_isKindOfClass(v41, v42) & 1) != 0 )
      objc_storeStrong((id *)&self->pinSHA256, v41);
    sub_10035F2CC(self->ssl, self->quicVersion != 1);
    v43 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", CFSTR("DLWQuicScoketObfsHeader")));
    objc_release(v41);
    if ( v43 )
    {
      v44 = objc_retainAutoreleasedReturnValue(
              +[DLWMkcpObfs obfsWithName:config:](
                &OBJC_CLASS___DLWMkcpObfs,
                "obfsWithName:config:",
                v43,
                __NSDictionary0__));
      obfs = self->obfs;
      self->obfs = v44;
      objc_release(obfs);
    }
    v62 = 12;
    arc4random_buf(&v63, 0xCu);
    v60 = 12;
    arc4random_buf(&v61, 0xCu);
    v46 = ngtcp2_settings_default_versioned(4, v55);
    v57 = ngtcp2_system_timestamp(v46);
    v58 = 0;
    v59 = 1200;
    v56 = 2;
    ngtcp2_transport_params_default_versioned(1, v64);
    v65 = vdupq_n_s64(0x20000u);
    v66 = v65;
    v69 = 7;
    v68 = 30000000000LL;
    v67 = xmmword_10055F070;
    v70 = 1;
    memcpy(__dst, &off_1007194C0, sizeof(__dst));
    v47 = ngtcp2_conn_client_new_versioned(
            &self->conn,
            &v62,
            &v60,
            &self->path,
            self->quicVersion,
            5,
            __dst,
            4,
            v55,
            1,
            v64,
            0,
            self);
    v26 = (_DWORD)v47 == 0;
    if ( (_DWORD)v47 )
    {
      if ( byte_100804E10 == 1 )
      {
        v48 = v47;
        v49 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v49, "log:format:", 3, CFSTR("ngtcp2_conn_client_new: %s"), ngtcp2_strerror(v48));
        objc_release(v49);
      }
    }
    else
    {
      ngtcp2_conn_set_tls_native_handle(self->conn, self->ssl);
    }
    objc_release(v43);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v25, "log:format:", 3, CFSTR("newQUICContextWithTLSProfile failed"));
      objc_release(v25);
    }
    v26 = 0;
  }
  objc_release(v17);
  objc_release(v16);
  objc_release(v9);
  objc_release(v8);
  return v26;
}
