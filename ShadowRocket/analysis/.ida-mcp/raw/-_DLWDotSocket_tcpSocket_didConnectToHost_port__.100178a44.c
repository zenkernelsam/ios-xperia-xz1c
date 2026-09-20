// -[DLWDotSocket tcpSocket:didConnectToHost:port:] @ 0x100178a44 size=0x19c
void __cdecl -[DLWDotSocket tcpSocket:didConnectToHost:port:](
        DLWDotSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v7; // x19
  id v8; // x20
  DLWLogger *v9; // x22
  id v10; // x23
  id v11; // x24
  const __CFString *v12; // x0
  __CFString *v13; // x25
  const __CFString *v14; // x8
  DLWBackend *v15; // x22
  DLWBackend *v16; // x22
  unsigned int v17; // w23

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket transportName](self, "transportName"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ALPN"));
    v13 = (__CFString *)v12;
    v14 = CFSTR("-");
    if ( v12 )
      v14 = v12;
    -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("dns over %@ <%@> alpn => %@"), v10, v11, v14);
    objc_release(v13);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  objc_release(v15);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    v17 = (unsigned int)-[DLWBackend backendHandshake](v16, "backendHandshake");
    objc_release(v16);
    if ( v17 )
      -[DLWDotSocket socketDidHandshake:](self, "socketDidHandshake:", v7);
    objc_msgSend(v7, "readDataWithTimeout:tag:", 3, -1.0);
  }
  else
  {
    -[DLWDotSocket socketDidHandshake:](self, "socketDidHandshake:", v7);
    objc_msgSend(v7, "readDataToLength:withTimeout:tag:", 2, 1, -1.0);
  }
  objc_release(v8);
  objc_release(v7);
}