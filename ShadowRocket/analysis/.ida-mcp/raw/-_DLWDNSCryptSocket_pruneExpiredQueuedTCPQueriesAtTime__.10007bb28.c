// -[DLWDNSCryptSocket pruneExpiredQueuedTCPQueriesAtTime:] @ 0x10007bb28 size=0x16c
void __cdecl -[DLWDNSCryptSocket pruneExpiredQueuedTCPQueriesAtTime:](DLWDNSCryptSocket *self, SEL a2, double a3)
{
  NSMutableArray *v5; // x21
  char *v6; // x20
  double v7; // d8
  NSMutableArray *v8; // x22
  void *v9; // x21
  double v10; // d0
  NSMutableArray *v11; // x22
  unsigned __int64 v12; // x20
  NSMutableArray *v13; // x21
  void *v14; // x22
  NSMutableArray *v15; // x20

  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  v6 = (char *)-[NSMutableArray count](v5, "count");
  objc_release(v5);
  if ( v6 > (char *)-[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead") )
  {
    v7 = a3 + -6.0;
    do
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
      v9 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v8, "objectAtIndexedSubscript:", --v6));
      objc_release(v8);
      if ( objc_msgSend(v9, "type") == (void *)1 )
      {
        objc_msgSend(v9, "createdAt");
        if ( v10 < v7 )
        {
          v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
          -[NSMutableArray removeObjectAtIndex:](v11, "removeObjectAtIndex:", v6);
          objc_release(v11);
        }
      }
      objc_release(v9);
    }
    while ( v6 > (char *)-[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead") );
  }
  v12 = -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead");
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  v14 = -[NSMutableArray count](v13, "count");
  objc_release(v13);
  if ( (void *)v12 == v14 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    -[NSMutableArray removeAllObjects](v15, "removeAllObjects");
    objc_release(v15);
    -[DLWDNSCryptSocket setTcpRequestHead:](self, "setTcpRequestHead:", 0);
  }
}