// -[DLWTailscaleTCPConnection start] @ 0x10013bb28
void __cdecl -[DLWTailscaleTCPConnection start](DLWTailscaleTCPConnection *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWChainSocket *v4; // x20
  OS_dispatch_queue *v5; // x21
  DLWChainSocket *v6; // x20
  DLWChainSocket *v7; // x20
  NSString *v8; // x21
  __int64 v9; // x22
  __int64 v10; // [xsp+8h] [xbp-28h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection queue](self, "queue"));
    v6 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
           v4,
           "initWithDelegate:delegateQueue:socketQueue:",
           self,
           v5,
           0);
    -[DLWTailscaleTCPConnection setSocket:](self, "setSocket:", v6);
    objc_release(v6);
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection host](self, "host"));
    v10 = 0;
    -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
      v7,
      "connectToHost:onPort:withTimeout:error:",
      v8,
      -[DLWTailscaleTCPConnection port](self, "port"),
      &v10,
      5.0);
    v9 = v10;
    objc_release(v8);
    objc_release(v7);
    if ( v9 )
      -[DLWTailscaleTCPConnection close](self, "close");
  }
}
