// -[DLWDNSCryptSocket queueQueryUntilCertificateReady:] @ 0x10007bc94 size=0x260
void __cdecl -[DLWDNSCryptSocket queueQueryUntilCertificateReady:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  double Current; // d8
  NSNumber *v6; // x21
  NSMutableDictionary *v7; // x23
  DLWLogger *v8; // x22
  NSMutableDictionary *v9; // x22
  void *v10; // x23
  NSMutableDictionary *v11; // x22
  void *v12; // x23
  __int64 v13; // x1
  NSMutableDictionary *v14; // x23
  DLWDNSCryptSession *v15; // x22
  unsigned __int8 v16; // w23
  DLWDNSServer *v17; // x22

  v4 = objc_retain(a3);
  Current = CFAbsoluteTimeGetCurrent();
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", sub_10007A814(v4)));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
  objc_release(v7);
  if ( v8 )
  {
    -[DLWLogger setQuery:](v8, "setQuery:", v4);
LABEL_10:
    objc_release(v8);
    goto LABEL_11;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
  v10 = -[NSMutableDictionary count](v9, "count");
  objc_release(v9);
  if ( (unsigned __int64)v10 >= 0x100 )
    -[DLWDNSCryptSocket pruneQueuedQueriesAtTime:](self, "pruneQueuedQueriesAtTime:", Current);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
  v12 = -[NSMutableDictionary count](v11, "count");
  objc_release(v11);
  if ( (unsigned __int64)v12 <= 0xFF )
  {
    v8 = (DLWLogger *)objc_opt_new(&OBJC_CLASS___DLWDNSCryptPendingQuery, v13);
    -[DLWLogger setQuery:](v8, "setQuery:", v4);
    -[DLWLogger setCreatedAt:](v8, "setCreatedAt:", Current);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v8, v6);
LABEL_9:
    objc_release(v14);
    goto LABEL_10;
  }
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = (NSMutableDictionary *)objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
    -[DLWLogger log:format:](
      v8,
      "log:format:",
      1,
      CFSTR("dnscrypt <%@> discard query because certificate queue is full"),
      v14);
    goto LABEL_9;
  }
LABEL_11:
  if ( !-[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate")
    && !-[DLWDNSCryptSocket waitingForCertificateRefresh](self, "waitingForCertificateRefresh") )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
    v16 = -[DLWDNSCryptSession isReady](v15, "isReady");
    objc_release(v15);
    if ( (v16 & 1) != 0 )
    {
      -[DLWDNSCryptSocket setWaitingForCertificateRefresh:](self, "setWaitingForCertificateRefresh:", 1);
      -[DLWDNSCryptSocket scheduleCertificateRefreshAfter:](self, "scheduleCertificateRefreshAfter:", 0.0);
    }
    else
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      -[DLWDNSCryptSocket beginCertificateFetchUsingTCP:](
        self,
        "beginCertificateFetchUsingTCP:",
        -[DLWDNSServer DNSCryptTCP](v17, "DNSCryptTCP"));
      objc_release(v17);
    }
  }
  objc_release(v6);
  objc_release(v4);
}