// -[DLWHTTP3Session start] @ 0x10005654c size=0x15c
bool __cdecl -[DLWHTTP3Session start](DLWHTTP3Session *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x20
  OS_dispatch_queue *v4; // x21
  DLWDispatchUDPSocket *v5; // x20
  DLWDispatchUDPSocket *v6; // x21
  unsigned int v7; // w20
  DLWLogger *v8; // x21
  NSString *v9; // x22
  DLWDispatchUDPSocket *v10; // x19

  -[DLWHTTP3Session cleanup](self, "cleanup");
  -[DLWHTTPSession setClosed:](self, "setClosed:", 0);
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchUDPSocket);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v5 = -[DLWDispatchUDPSocket initWithDelegate:queue:](v3, "initWithDelegate:queue:", self, v4);
  -[DLWHTTP3Session setSocket:](self, "setSocket:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
  v7 = -[DLWDispatchUDPSocket createSocket](v6, "createSocket");
  objc_release(v6);
  if ( v7 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("http3 session <%@> did start"), v9);
      objc_release(v9);
      objc_release(v8);
    }
    -[DLWHTTP3Session setupTimer](self, "setupTimer");
    -[DLWHTTP3Session setupQuic](self, "setupQuic");
    -[DLWHTTP3Session flushEgress](self, "flushEgress");
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    -[DLWDispatchUDPSocket setupReadWriteEvent](v10, "setupReadWriteEvent");
    objc_release(v10);
  }
  return v7;
}