// -[DLWDNSCryptSocket startNextTCPRequest] @ 0x10007ccd8 size=0x3fc
void __cdecl -[DLWDNSCryptSocket startNextTCPRequest](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDNSCryptTCPRequest *v3; // x20
  id v4; // x0
  void *v5; // x20
  double Current; // d8
  double v7; // d0
  void *v8; // x23
  DLWDNSCryptSession *v9; // x27
  void *v10; // x28
  id v11; // x26
  id v12; // x25
  DLWLogger *v13; // x24
  void *v14; // x23
  DLWLogger *v15; // x23
  id v16; // x26
  void *v17; // x27
  void *v18; // x23
  id v19; // x23
  DLWDotSocket *v20; // x21
  DLWDotSocket *v21; // x21
  OS_dispatch_queue *v22; // x22
  DLWDotSocket *v23; // x21
  DLWDotSocket *v24; // x21
  id v25; // x22
  DLWDotSocket *v26; // x19
  id v27; // [xsp+10h] [xbp-70h] BYREF
  id v28; // [xsp+18h] [xbp-68h] BYREF

  if ( -[DLWDNSCryptSocket closed](self, "closed") )
    return;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
  objc_release(v3);
  if ( v3 )
    return;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket dequeueTCPRequest](self, "dequeueTCPRequest"));
  if ( !v4 )
    return;
  v5 = v4;
  while ( 1 )
  {
    if ( !objc_msgSend(v5, "type") )
    {
      if ( !-[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate") )
        goto LABEL_21;
      v18 = objc_msgSend(v5, "certificateGeneration");
      if ( v18 != (void *)-[DLWDNSCryptSocket certificateGeneration](self, "certificateGeneration") )
        goto LABEL_21;
    }
    if ( objc_msgSend(v5, "type") != (void *)1 )
      break;
    Current = CFAbsoluteTimeGetCurrent();
    objc_msgSend(v5, "createdAt");
    if ( Current - v7 < 6.0 )
      break;
    if ( byte_100804E10 == 1 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
      -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("dnscrypt <%@> discard expired TCP query"), v12);
LABEL_20:
      objc_release(v12);
      objc_release(v13);
    }
LABEL_21:
    v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket dequeueTCPRequest](self, "dequeueTCPRequest"));
    objc_release(v5);
    v5 = v19;
    if ( !v19 )
      return;
  }
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "query"));
  if ( objc_msgSend(v5, "type") != (void *)1 )
    goto LABEL_24;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "query"));
  v27 = 0;
  v28 = 0;
  v11 = objc_retainAutoreleasedReturnValue(
          -[DLWDNSCryptSession encryptQuery:tcp:clientNonce:error:](
            v9,
            "encryptQuery:tcp:clientNonce:error:",
            v10,
            1,
            &v28,
            &v27));
  v12 = objc_retain(v28);
  v13 = (DLWLogger *)objc_retain(v27);
  objc_release(v8);
  objc_release(v10);
  objc_release(v9);
  objc_msgSend(v5, "setNonce:", v12);
  if ( !v11 )
  {
    if ( -[DLWLogger code](v13, "code") == (void *)4 )
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "query"));
      -[DLWDNSCryptSocket queueQueryUntilCertificateReady:](self, "queueQueryUntilCertificateReady:", v14);
      objc_release(v14);
    }
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWLogger localizedDescription](v13, "localizedDescription"));
      -[DLWLogger log:format:](v15, "log:format:", 1, CFSTR("dnscrypt <%@> encrypt TCP query failed => %@"), v16, v17);
      objc_release(v17);
      objc_release(v16);
      objc_release(v15);
    }
    goto LABEL_20;
  }
  objc_release(v12);
  objc_release(v13);
  v8 = v11;
LABEL_24:
  -[DLWDNSCryptSocket setCurrentTCPRequest:](self, "setCurrentTCPRequest:", v5);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
  objc_release(v20);
  if ( !v20 )
  {
    v21 = objc_alloc(&OBJC_CLASS___DLWDotSocket);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v23 = -[DLWDotSocket initWithDelegate:queue:](v21, "initWithDelegate:queue:", self, v22);
    -[DLWDNSCryptSocket setTcpSocket:](self, "setTcpSocket:", v23);
    objc_release(v23);
    objc_release(v22);
    v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket plainTCPServer](self, "plainTCPServer"));
    -[DLWDotSocket connectWithServer:](v24, "connectWithServer:", v25);
    objc_release(v25);
    objc_release(v24);
  }
  -[DLWDNSCryptSocket scheduleTCPTimeout](self, "scheduleTCPTimeout");
  v26 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
  -[DLWDotSocket writeData:](v26, "writeData:", v8);
  objc_release(v26);
  objc_release(v8);
  objc_release(v5);
}