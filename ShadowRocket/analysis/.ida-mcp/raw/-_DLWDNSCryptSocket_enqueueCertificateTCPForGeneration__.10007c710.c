// -[DLWDNSCryptSocket enqueueCertificateTCPForGeneration:] @ 0x10007c710 size=0x1c0
void __cdecl -[DLWDNSCryptSocket enqueueCertificateTCPForGeneration:](
        DLWDNSCryptSocket *self,
        SEL a2,
        unsigned __int64 a3)
{
  unsigned __int64 i; // x22
  NSMutableArray *v6; // x21
  void *v7; // x23
  NSMutableArray *v8; // x23
  void *v9; // x21
  DLWDNSCryptTCPRequest *v10; // x21
  __int64 v11; // x1
  DLWDNSCryptTCPRequest *v12; // x22
  void *v13; // x23
  NSData *v14; // x22
  NSMutableArray *v15; // x20

  -[DLWDNSCryptSocket cancelCertificateFetchTimeout](self, "cancelCertificateFetchTimeout");
  for ( i = -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead"); ; ++i )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    v7 = -[NSMutableArray count](v6, "count");
    objc_release(v6);
    if ( i >= (unsigned __int64)v7 )
      break;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v8, "objectAtIndexedSubscript:", i));
    objc_release(v8);
    if ( !objc_msgSend(v9, "type") && objc_msgSend(v9, "certificateGeneration") == (void *)a3 )
      goto LABEL_10;
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
  if ( -[DLWDNSCryptTCPRequest type](v10, "type") )
  {
    objc_release(v10);
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
    v13 = -[DLWDNSCryptTCPRequest certificateGeneration](v12, "certificateGeneration");
    objc_release(v12);
    objc_release(v10);
    if ( v13 == (void *)a3 )
      return;
  }
  v9 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSCryptTCPRequest, v11);
  objc_msgSend(v9, "setType:", 0);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateQuery](self, "certificateQuery"));
  objc_msgSend(v9, "setQuery:", v14);
  objc_release(v14);
  objc_msgSend(v9, "setCertificateGeneration:", a3);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  -[NSMutableArray insertObject:atIndex:](
    v15,
    "insertObject:atIndex:",
    v9,
    -[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead"));
  objc_release(v15);
  -[DLWDNSCryptSocket startNextTCPRequest](self, "startNextTCPRequest");
LABEL_10:
  objc_release(v9);
}