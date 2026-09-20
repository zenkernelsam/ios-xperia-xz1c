// -[DLWDNSCryptSocket initWithDelegate:queue:] @ 0x10007a918 size=0xb0
DLWDNSCryptSocket *__cdecl -[DLWDNSCryptSocket initWithDelegate:queue:](DLWDNSCryptSocket *self, SEL a2, id a3, id a4)
{
  __int64 v4; // x1
  DLWDNSCryptSocket *v5; // x19
  __int64 v6; // x0
  NSMutableDictionary *queuedQueries; // x8
  __int64 v8; // x1
  __int64 v9; // x0
  NSMutableDictionary *pendingQueries; // x8
  __int64 v11; // x1
  __int64 v12; // x0
  NSMutableArray *tcpRequests; // x8
  objc_super v15; // [xsp+0h] [xbp-20h] BYREF

  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___DLWDNSCryptSocket;
  v5 = -[DLWDNSBaseSocket initWithDelegate:queue:](&v15, "initWithDelegate:queue:", a3, a4);
  if ( v5 )
  {
    v6 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
    queuedQueries = v5->_queuedQueries;
    v5->_queuedQueries = (NSMutableDictionary *)v6;
    objc_release(queuedQueries);
    v9 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v8);
    pendingQueries = v5->_pendingQueries;
    v5->_pendingQueries = (NSMutableDictionary *)v9;
    objc_release(pendingQueries);
    v12 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v11);
    tcpRequests = v5->_tcpRequests;
    v5->_tcpRequests = (NSMutableArray *)v12;
    objc_release(tcpRequests);
  }
  return v5;
}