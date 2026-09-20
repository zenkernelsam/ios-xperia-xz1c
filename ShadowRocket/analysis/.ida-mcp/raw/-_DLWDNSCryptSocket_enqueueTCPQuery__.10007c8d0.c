// -[DLWDNSCryptSocket enqueueTCPQuery:] @ 0x10007c8d0 size=0x140
void __cdecl -[DLWDNSCryptSocket enqueueTCPQuery:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  double Current; // d8
  __int64 v6; // x1
  DLWLogger *v7; // x21
  id v8; // x20
  NSMutableArray *v9; // x22

  v4 = objc_retain(a3);
  Current = CFAbsoluteTimeGetCurrent();
  if ( -[DLWDNSCryptSocket queuedTCPRequestCount](self, "queuedTCPRequestCount") >= 0x100 )
    -[DLWDNSCryptSocket pruneExpiredQueuedTCPQueriesAtTime:](self, "pruneExpiredQueuedTCPQueriesAtTime:", Current);
  if ( -[DLWDNSCryptSocket queuedTCPRequestCount](self, "queuedTCPRequestCount") < 0x100 )
  {
    v7 = (DLWLogger *)objc_opt_new(&OBJC_CLASS___DLWDNSCryptTCPRequest, v6);
    -[DLWLogger setType:](v7, "setType:", 1);
    -[DLWLogger setQuery:](v7, "setQuery:", v4);
    -[DLWLogger setCreatedAt:](v7, "setCreatedAt:", Current);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    -[NSMutableArray addObject:](v9, "addObject:", v7);
    objc_release(v9);
    -[DLWDNSCryptSocket startNextTCPRequest](self, "startNextTCPRequest");
    goto LABEL_7;
  }
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
    -[DLWLogger log:format:](v7, "log:format:", 1, CFSTR("dnscrypt <%@> discard TCP query because queue is full"), v8);
    objc_release(v8);
LABEL_7:
    objc_release(v7);
  }
  objc_release(v4);
}