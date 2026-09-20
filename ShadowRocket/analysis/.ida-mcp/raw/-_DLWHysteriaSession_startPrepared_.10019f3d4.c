// -[DLWHysteriaSession startPrepared] @ 0x10019f3d4 size=0x180
void __cdecl -[DLWHysteriaSession startPrepared](DLWHysteriaSession *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x20
  OS_dispatch_queue *v4; // x21
  DLWDispatchUDPSocket *v5; // x20
  DLWDispatchUDPSocket *v6; // x20
  DLWLogger *v7; // x20
  NSString *v8; // x21
  DLWDispatchUDPSocket *v9; // x20
  id v10; // x21

  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchUDPSocket);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v5 = -[DLWDispatchUDPSocket initWithDelegate:queue:](v3, "initWithDelegate:queue:", self, v4);
  -[DLWHysteriaSession setSocket:](self, "setSocket:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
  LODWORD(v4) = -[DLWDispatchUDPSocket createSocket](v6, "createSocket");
  objc_release(v6);
  if ( (_DWORD)v4 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("hysteria session <%@> did start"), v8);
      objc_release(v8);
      objc_release(v7);
    }
    -[DLWHysteriaSession setupTimer](self, "setupTimer");
    -[DLWHysteriaSession setupQuicConnection](self, "setupQuicConnection");
    -[DLWHysteriaSession flushEgress](self, "flushEgress");
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    -[DLWDispatchUDPSocket setupReadWriteEvent](v9, "setupReadWriteEvent");
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket errorString](v9, "errorString"));
    -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v10);
    objc_release(v10);
  }
  objc_release(v9);
}