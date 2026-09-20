// -[DLWDNSCryptSocket removeQueuedCertificateRequests] @ 0x10007b834 size=0x138
void __cdecl -[DLWDNSCryptSocket removeQueuedCertificateRequests](DLWDNSCryptSocket *self, SEL a2)
{
  NSMutableArray *v3; // x21
  char *v4; // x20
  NSMutableArray *v5; // x21
  void *v6; // x22
  void *v7; // x23
  unsigned __int64 v8; // x20
  NSMutableArray *v9; // x21
  void *v10; // x22
  NSMutableArray *v11; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  v4 = (char *)-[NSMutableArray count](v3, "count");
LABEL_2:
  objc_release(v3);
  while ( v4 > (char *)-[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v5, "objectAtIndexedSubscript:", --v4));
    v7 = objc_msgSend(v6, "type");
    objc_release(v6);
    objc_release(v5);
    if ( !v7 )
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
      -[NSMutableArray removeObjectAtIndex:](v3, "removeObjectAtIndex:", v4);
      goto LABEL_2;
    }
  }
  v8 = -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  v10 = -[NSMutableArray count](v9, "count");
  objc_release(v9);
  if ( (void *)v8 == v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    -[NSMutableArray removeAllObjects](v11, "removeAllObjects");
    objc_release(v11);
    -[DLWDNSCryptSocket setTcpRequestHead:](self, "setTcpRequestHead:", 0);
  }
}