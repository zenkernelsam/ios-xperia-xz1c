// -[DLWV2raySession kcpSSLHandshake] @ 0x1001436fc size=0x1cc
void __cdecl -[DLWV2raySession kcpSSLHandshake](DLWV2raySession *self, SEL a2)
{
  int v3; // w0
  int v4; // w21
  id v5; // x20
  unsigned int v6; // w21
  DLWLogger *v7; // x20
  NSString *v8; // x21
  DLWServer *v9; // x20
  NSDictionary *v10; // x20
  NSError *v11; // x21
  DLWMuxSessionDelegate *v12; // x22

  v3 = OpenSSLHandshake((__int64 *)self->kcpSSLRef);
  if ( v3 != -9803 )
  {
    v4 = v3;
    if ( v3 )
    {
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObject:forKey:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObject:forKey:",
                CFSTR("Error code definition can be found in Apple's SecureTransport.h"),
                NSLocalizedRecoverySuggestionErrorKey));
      v11 = objc_retainAutoreleasedReturnValue(
              +[NSError errorWithDomain:code:userInfo:](
                &OBJC_CLASS___NSError,
                "errorWithDomain:code:userInfo:",
                CFSTR("kCFStreamErrorDomainSSL"),
                v4,
                v10));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v12, "muxSessionDidDisconnect:withError:", self, v11);
      objc_release(v12);
      objc_release(v11);
LABEL_9:
      objc_release(v10);
      return;
    }
    v5 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    v6 = (unsigned int)objc_msgSend(v5, "backendHandshake");
    objc_release(v5);
    if ( v6 )
    {
      if ( byte_100804E10 == 1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("v2ray session <%@> mkcp handshaked"), v8);
        objc_release(v8);
        objc_release(v7);
      }
      -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      -[DLWServer setFails:](v9, "setFails:", 0);
      objc_release(v9);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[NSDictionary muxSessionDidHandshake:](v10, "muxSessionDidHandshake:", self);
      goto LABEL_9;
    }
  }
}