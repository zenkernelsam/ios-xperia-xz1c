// -[DLWDohSocket tcpSocket:didConnectToHost:port:] @ 0x1001a876c size=0x17c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDohSocket tcpSocket:didConnectToHost:port:](
        DLWDohSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x20
  DLWLogger *v10; // x23
  DLWDNSServer *v11; // x24
  NSString *v12; // x25
  const __CFString *v13; // x0
  __CFString *v14; // x26
  const __CFString *v15; // x8
  DLWBackend *v16; // x0
  DLWBackend *v17; // x22
  DLWBackend *v18; // x23
  unsigned int v19; // w24

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v11, "address"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "ALPN"));
    v14 = (__CFString *)v13;
    v15 = CFSTR("-");
    if ( v13 )
      v15 = v13;
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("dns over https <%@> connect address => %@:%hu alpn => %@"),
      v12,
      v9,
      v5,
      v15);
    objc_release(v14);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  if ( !v16
    || (v17 = v16,
        v18 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend")),
        v19 = (unsigned int)-[DLWBackend backendHandshake](v18, "backendHandshake"),
        objc_release(v18),
        objc_release(v17),
        v19) )
  {
    -[DLWDohSocket socketDidHandshake:](self, "socketDidHandshake:", v8);
  }
  objc_msgSend(v8, "readDataWithTimeout:tag:", 1, -1.0);
  objc_release(v9);
  objc_release(v8);
}