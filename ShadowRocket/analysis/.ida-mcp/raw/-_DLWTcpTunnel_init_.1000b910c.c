// -[DLWTcpTunnel init] @ 0x1000b910c size=0x158
DLWTcpTunnel *__cdecl -[DLWTcpTunnel init](DLWTcpTunnel *self, SEL a2)
{
  DLWTcpTunnel *v2; // x19
  id v3; // x20
  NSMutableDictionary *v4; // x21
  __int64 v5; // x0
  id v6; // x21
  DLWTcpMatchScheduler *v7; // x21
  OS_dispatch_queue *v8; // x22
  DLWTcpMatchScheduler *v9; // x21
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWTcpTunnel;
  v2 = -[DLWTcpTunnel init](&v11, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    -[DLWTcpTunnel setMaxReadLength:](
      v2,
      "setMaxReadLength:",
      objc_msgSend(v3, "integerForKey:", CFSTR("group.com.liguangming.TcpMaxReadLength.v2")));
    -[DLWTcpTunnel setVerbose:](
      v2,
      "setVerbose:",
      objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.ProxyLoggingEnabled")));
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             16));
    -[DLWTcpTunnel setStreams:](v2, "setStreams:", v4);
    objc_release(v4);
    v6 = objc_retainAutoreleasedReturnValue((id)sub_1000B81E8(v5));
    -[DLWTcpTunnel setQueue:](v2, "setQueue:", v6);
    objc_release(v6);
    v7 = objc_alloc(&OBJC_CLASS___DLWTcpMatchScheduler);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel queue](v2, "queue"));
    v9 = -[DLWTcpMatchScheduler initWithQueue:](v7, "initWithQueue:", v8);
    -[DLWTcpTunnel setMatchScheduler:](v2, "setMatchScheduler:", v9);
    objc_release(v9);
    objc_release(v8);
    -[DLWTcpTunnel setupNetIf](v2, "setupNetIf");
    objc_release(v3);
  }
  return v2;
}