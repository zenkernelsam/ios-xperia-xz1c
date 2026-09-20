// -[DLWDotSocket upgrade] @ 0x1001780f0 size=0x230
bool __cdecl -[DLWDotSocket upgrade](DLWDotSocket *self, SEL a2)
{
  int v3; // w19
  DLWLogger *v4; // x21
  id v5; // x22
  id v6; // x23
  DLWBackend *v7; // x21
  DLWBackend *v8; // x21
  DLWChainSocket *v9; // x23
  OS_dispatch_queue *v10; // x21
  OS_dispatch_queue *v11; // x22
  DLWChainSocket *v12; // x23

  v3 = -[DLWDotSocket upgraded](self, "upgraded");
  -[DLWDotSocket setUpgraded:](self, "setUpgraded:", (unsigned int)(v3 + 1));
  if ( v3 <= 3 )
  {
    if ( byte_100804E10 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket transportName](self, "transportName"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
      -[DLWLogger log:format:](
        v4,
        "log:format:",
        3,
        CFSTR("dns over %@ <%@> upgrade => %d"),
        v5,
        v6,
        -[DLWDotSocket upgraded](self, "upgraded"));
      objc_release(v6);
      objc_release(v5);
      objc_release(v4);
    }
    self->flags &= ~2u;
    -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
    -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
      -[DLWBackend setDelegate:](v8, "setDelegate:", 0);
      objc_release(v8);
      -[DLWDobSocket setBackend:](self, "setBackend:", 0);
    }
    v9 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v12 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            v9,
            "initWithDelegate:delegateQueue:socketQueue:",
            self,
            v10,
            v11);
    -[DLWDobSocket setSocket:](self, "setSocket:", v12);
    goto LABEL_9;
  }
  if ( byte_100804E10 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = (OS_dispatch_queue *)objc_retainAutoreleasedReturnValue(-[DLWDotSocket transportName](self, "transportName"));
    v12 = (DLWChainSocket *)objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
    -[OS_dispatch_queue log:format:](v10, "log:format:", 3, CFSTR("dns over %@ <%@> upgrade failed"), v11, v12);
LABEL_9:
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
  }
  return v3 < 4;
}