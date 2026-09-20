// -[DLWDNSCryptSocket hasQueuedTCPQueryWithIdentifier:otherId:] @ 0x10007abc4 size=0x16c
bool __cdecl -[DLWDNSCryptSocket hasQueuedTCPQueryWithIdentifier:otherId:](
        DLWDNSCryptSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4)
{
  int v4; // w20
  int v5; // w21
  DLWDNSCryptTCPRequest *v7; // x19
  NSData *v8; // x23
  int v9; // w24
  bool v10; // w23
  unsigned __int64 i; // x23
  NSMutableArray *v12; // x24
  void *v13; // x25
  NSMutableArray *v14; // x25
  void *v15; // x24
  void *v16; // x26
  int v17; // w25

  v4 = a4;
  v5 = a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
  if ( (void *)-[DLWDNSCryptTCPRequest type](v7, "type") != (void *)1
    || (v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptTCPRequest query](v7, "query")),
        v9 = sub_10007A814(v8),
        objc_release(v8),
        v10 = 1,
        v9 != v5)
    && v9 != v4 )
  {
    for ( i = -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead"); ; ++i )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
      v13 = -[NSMutableArray count](v12, "count");
      objc_release(v12);
      if ( i >= (unsigned __int64)v13 )
      {
        v10 = 0;
        goto LABEL_11;
      }
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
      v15 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v14, "objectAtIndexedSubscript:", i));
      objc_release(v14);
      if ( objc_msgSend(v15, "type") == (void *)1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "query"));
        v17 = sub_10007A814(v16);
        objc_release(v16);
        if ( v17 == v5 || v17 == v4 )
          break;
      }
      objc_release(v15);
    }
    objc_release(v15);
    v10 = 1;
  }
LABEL_11:
  objc_release(v7);
  return v10;
}