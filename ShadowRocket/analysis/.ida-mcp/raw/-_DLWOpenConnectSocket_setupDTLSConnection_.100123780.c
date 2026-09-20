// -[DLWOpenConnectSocket setupDTLSConnection] @ 0x100123780
void __cdecl -[DLWOpenConnectSocket setupDTLSConnection](DLWOpenConnectSocket *self, SEL a2)
{
  __int64 v3; // x0
  ssl_ctx_st *v4; // x0
  __int64 v5; // x0
  __int64 v6; // x0
  bio_st *v7; // x0
  DLWServer *v8; // x20
  unsigned int v9; // w21
  DLWServer *v10; // x20
  NSString *v11; // x21
  NSUInteger v12; // x22
  ssl_st *dtls_ssl; // x21
  DLWServer *v14; // x0
  DLWServer *v15; // x20
  NSString *v16; // x0
  NSString *v17; // x22
  NSString *v18; // x21
  NSCharacterSet *v19; // x22
  NSString *v20; // x20
  id v21; // x21
  __int64 v22; // x22
  NSData *v23; // x23
  void *v24; // x24
  NSData *v25; // x25
  NSString *v26; // x24
  const char *v27; // x23
  const char **v28; // x24
  __int64 v29; // x25
  __int64 v30; // x1
  time_t v31; // x0
  __int64 v32; // x1
  DLWUdpSocket *v33; // x22
  NSString *v34; // x23
  OS_dispatch_queue *v35; // x24
  DLWUdpSocket *v36; // x0
  DLWUdpSocket *dtlsSocket; // x8
  DLWUdpSocket *v38; // x22
  NSString *v39; // x23

  v3 = sub_10031A41C(self, a2);
  v4 = (ssl_ctx_st *)sub_100359F54(v3);
  self->_dtls_ctx = v4;
  self->_dtls_ssl = (ssl_st *)sub_10035A968(v4);
  v5 = sub_1002A3C54();
  self->_dtls_rbio = (bio_st *)sub_1002A2DDC(v5);
  v6 = sub_1002A3C54();
  v7 = (bio_st *)sub_1002A2DDC(v6);
  self->_dtls_wbio = v7;
  sub_10035B988(self->_dtls_ssl, self->_dtls_rbio, v7);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v9 = -[DLWServer allowInsecure](v8, "allowInsecure");
  objc_release(v8);
  if ( v9 )
    SSL_set_verify_enabled((__int64)self->_dtls_ssl, 0);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v10, "peer"));
  v12 = -[NSString length](v11, "length");
  objc_release(v11);
  objc_release(v10);
  dtls_ssl = self->_dtls_ssl;
  v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v15 = v14;
  if ( v12 )
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v14, "peer"));
  else
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v14, "host"));
  v17 = v16;
  SSL_set_tlsext_idna_sni((__int64)dtls_ssl, v16);
  objc_release(v17);
  objc_release(v15);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSessionID](self, "dtlsSessionID"));
  v19 = objc_retainAutoreleasedReturnValue(
          +[NSCharacterSet whitespaceAndNewlineCharacterSet](
            &OBJC_CLASS___NSCharacterSet,
            "whitespaceAndNewlineCharacterSet"));
  v20 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](v18, "stringByTrimmingCharactersInSet:", v19));
  objc_release(v19);
  objc_release(v18);
  v21 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dataFromHexString:](self, "dataFromHexString:", v20));
  -[DLWOpenConnectSocket setDtlsSessionID:](self, "setDtlsSessionID:", 0);
  v22 = sub_1003651DC(self->_dtls_ctx);
  sub_100365300(v22, objc_msgSend(objc_retainAutorelease(v21), "bytes"), objc_msgSend(v21, "length"));
  v23 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsMasterSecret](self, "dtlsMasterSecret"));
  v24 = -[NSData bytes](objc_retainAutorelease(v23), "bytes");
  v25 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsMasterSecret](self, "dtlsMasterSecret"));
  sub_1003653DC(v22, v24, -[NSData length](v25, "length"));
  objc_release(v25);
  objc_release(v23);
  sub_100367B48(v22, 65277);
  v26 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket cipherSuite](self, "cipherSuite"));
  v27 = -[NSString UTF8String](objc_retainAutorelease(v26), "UTF8String");
  objc_release(v26);
  if ( !v27 )
    goto LABEL_12;
  v28 = (const char **)&unk_10071BBB8;
  v29 = 5;
  while ( strcmp(*(v28 - 1), v27) )
  {
    v28 += 2;
    if ( !--v29 )
      goto LABEL_12;
  }
  v30 = sub_100351B84(*(unsigned __int16 *)v28);
  if ( !v30 )
LABEL_12:
    v30 = sub_100351B84(49199);
  sub_100365474(v22, v30);
  sub_100365508(v22, 86400);
  v31 = time(0);
  sub_1003654C4(v22, v31);
  sub_1003658B0(self->_dtls_ssl, v22);
  sub_100365228(v22, v32);
  sub_10035F014(self->_dtls_ssl, 0, self);
  sub_10035B860(self->_dtls_ssl);
  v33 = objc_alloc(&OBJC_CLASS___DLWUdpSocket);
  v34 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
  v35 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v36 = -[DLWUdpSocket initWithSocketId:delegate:queue:](v33, "initWithSocketId:delegate:queue:", v34, self, v35);
  dtlsSocket = self->_dtlsSocket;
  self->_dtlsSocket = v36;
  objc_release(dtlsSocket);
  objc_release(v35);
  objc_release(v34);
  v38 = self->_dtlsSocket;
  v39 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket host](self, "host"));
  -[DLWUdpSocket connectToHost:port:](
    v38,
    "connectToHost:port:",
    v39,
    -[DLWOpenConnectSocket dtlsPort](self, "dtlsPort"));
  objc_release(v39);
  objc_release(v21);
  objc_release(v20);
}
