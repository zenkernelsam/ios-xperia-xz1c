// -[DLWDNSCryptSocket dequeueTCPRequest] @ 0x10007b9c0 size=0x168
id __cdecl -[DLWDNSCryptSocket dequeueTCPRequest](DLWDNSCryptSocket *self, SEL a2)
{
  NSMutableArray *v3; // x21
  unsigned __int64 v4; // x20
  void *v5; // x20
  unsigned __int64 v6; // x21
  NSMutableArray *v7; // x22
  void *v8; // x23
  NSMutableArray *v9; // x21
  unsigned __int64 v10; // x21
  NSMutableArray *v11; // x22
  void *v12; // x23

  if ( !-[DLWDNSCryptSocket queuedTCPRequestCount](self, "queuedTCPRequestCount") )
  {
    v5 = 0;
    return objc_autoreleaseReturnValue(v5);
  }
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  v4 = -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead");
  -[DLWDNSCryptSocket setTcpRequestHead:](self, "setTcpRequestHead:", v4 + 1);
  v5 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v3, "objectAtIndexedSubscript:", v4));
  objc_release(v3);
  v6 = -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  v8 = -[NSMutableArray count](v7, "count");
  objc_release(v7);
  if ( (void *)v6 == v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    -[NSMutableArray removeAllObjects](v9, "removeAllObjects");
LABEL_4:
    objc_release(v9);
    -[DLWDNSCryptSocket setTcpRequestHead:](self, "setTcpRequestHead:", 0);
    return objc_autoreleaseReturnValue(v5);
  }
  if ( -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead") >= 0x20 )
  {
    v10 = -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead");
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    v12 = -[NSMutableArray count](v11, "count");
    objc_release(v11);
    if ( (unsigned __int64)v12 <= 2 * v10 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
      -[NSMutableArray removeObjectsInRange:](
        v9,
        "removeObjectsInRange:",
        0,
        -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead"));
      goto LABEL_4;
    }
  }
  return objc_autoreleaseReturnValue(v5);
}