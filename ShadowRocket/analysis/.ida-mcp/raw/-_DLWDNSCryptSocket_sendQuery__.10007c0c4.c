// -[DLWDNSCryptSocket sendQuery:] @ 0x10007c0c4 size=0x230
void __cdecl -[DLWDNSCryptSocket sendQuery:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSServer *v5; // x20
  unsigned int v6; // w21
  DLWDNSCryptSession *v7; // x24
  id v8; // x20
  id v9; // x21
  id v10; // x22
  __int64 v11; // x1
  DLWLogger *v12; // x24
  NSMutableDictionary *v13; // x25
  DLWDNSPlainSocket *v14; // x23
  void *v15; // x25
  id v16; // [xsp+10h] [xbp-50h] BYREF
  id v17; // [xsp+18h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v6 = -[DLWDNSServer DNSCryptTCP](v5, "DNSCryptTCP");
  objc_release(v5);
  if ( !v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
    v16 = 0;
    v17 = 0;
    v8 = objc_retainAutoreleasedReturnValue(
           -[DLWDNSCryptSession encryptQuery:tcp:clientNonce:error:](
             v7,
             "encryptQuery:tcp:clientNonce:error:",
             v4,
             0,
             &v17,
             &v16));
    v9 = objc_retain(v17);
    v10 = objc_retain(v16);
    objc_release(v7);
    if ( v8 )
    {
      v12 = (DLWLogger *)objc_opt_new(&OBJC_CLASS___DLWDNSCryptPendingQuery, v11);
      -[DLWLogger setQuery:](v12, "setQuery:", v4);
      -[DLWLogger setCreatedAt:](v12, "setCreatedAt:", CFAbsoluteTimeGetCurrent());
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket pendingQueries](self, "pendingQueries"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v13, "setObject:forKeyedSubscript:", v12, v9);
      objc_release(v13);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
      -[DLWDNSPlainSocket writeData:](v14, "writeData:", v8);
    }
    else
    {
      if ( objc_msgSend(v10, "code") == (void *)5 )
      {
        -[DLWDNSCryptSocket enqueueTCPQuery:](self, "enqueueTCPQuery:", v4);
        goto LABEL_12;
      }
      if ( objc_msgSend(v10, "code") == (void *)4 )
      {
        -[DLWDNSCryptSocket queueQueryUntilCertificateReady:](self, "queueQueryUntilCertificateReady:", v4);
        goto LABEL_12;
      }
      if ( byte_100804E10 != 1 )
        goto LABEL_12;
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v14 = (DLWDNSPlainSocket *)objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "localizedDescription"));
      -[DLWLogger log:format:](v12, "log:format:", 1, CFSTR("dnscrypt <%@> encrypt query failed => %@"), v14, v15);
      objc_release(v15);
    }
    objc_release(v14);
    objc_release(v12);
LABEL_12:
    objc_release(v8);
    objc_release(v9);
    objc_release(v10);
    goto LABEL_13;
  }
  -[DLWDNSCryptSocket enqueueTCPQuery:](self, "enqueueTCPQuery:", v4);
LABEL_13:
  objc_release(v4);
}