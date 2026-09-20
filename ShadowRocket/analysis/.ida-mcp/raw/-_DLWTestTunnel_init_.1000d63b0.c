// -[DLWTestTunnel init] @ 0x1000d63b0 size=0xc8
DLWTestTunnel *__cdecl -[DLWTestTunnel init](DLWTestTunnel *self, SEL a2)
{
  DLWTestTunnel *v2; // x19
  dispatch_queue_t v3; // x20
  __int64 v4; // x1
  void *v5; // x20
  id v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWTestTunnel;
  v2 = -[DLWTestTunnel init](&v8, "init");
  if ( v2 )
  {
    v3 = dispatch_queue_create("DLWTestTunnel.queue", 0);
    -[DLWTestTunnel setQueue:](v2, "setQueue:", v3);
    objc_release(v3);
    v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
    -[DLWTestTunnel setPingStreams:](v2, "setPingStreams:", v5);
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWMessageChannel ping](&OBJC_CLASS___DLWMessageChannel, "ping"));
    -[DLWTestTunnel setChannel:](v2, "setChannel:", v6);
    objc_release(v6);
    -[DLWTestTunnel setupTimer](v2, "setupTimer");
  }
  return v2;
}