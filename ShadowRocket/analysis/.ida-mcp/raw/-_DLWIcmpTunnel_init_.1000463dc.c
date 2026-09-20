// -[DLWIcmpTunnel init] @ 0x1000463dc size=0xe0
DLWIcmpTunnel *__cdecl -[DLWIcmpTunnel init](DLWIcmpTunnel *self, SEL a2)
{
  DLWIcmpTunnel *v2; // x0
  DLWIcmpTunnel *v3; // x19
  __int64 v4; // x1
  void *v5; // x20
  dispatch_queue_t v6; // x20
  NSObject *v7; // x20
  objc_super v9; // [xsp+0h] [xbp-20h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWIcmpTunnel;
  v2 = -[DLWIcmpTunnel init](&v9, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWIcmpTunnel setSocketFD:](v2, "setSocketFD:", 0xFFFFFFFFLL);
    -[DLWIcmpTunnel setSocketFD6:](v3, "setSocketFD6:", 0xFFFFFFFFLL);
    v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
    -[DLWIcmpTunnel setHeaders:](v3, "setHeaders:", v5);
    objc_release(v5);
    v6 = dispatch_queue_create("DLWIcmpTunnel.queue", 0);
    -[DLWIcmpTunnel setQueue:](v3, "setQueue:", v6);
    objc_release(v6);
    v3->IsOnTargetQueueKey = &v3->IsOnTargetQueueKey;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel queue](v3, "queue"));
    dispatch_queue_set_specific(v7, v3->IsOnTargetQueueKey, v3, 0);
    objc_release(v7);
  }
  return v3;
}