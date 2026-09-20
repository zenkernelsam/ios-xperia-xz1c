// -[DLWUdpTunnel init] @ 0x1001b5cec size=0xfc
DLWUdpTunnel *__cdecl -[DLWUdpTunnel init](DLWUdpTunnel *self, SEL a2)
{
  DLWUdpTunnel *v2; // x19
  dispatch_queue_t v3; // x20
  __int64 v4; // x1
  void *v5; // x20
  __int64 v6; // x1
  void *v7; // x20
  GCDExpiringKeySet *v8; // x20
  objc_super v10; // [xsp+0h] [xbp-20h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWUdpTunnel;
  v2 = -[DLWUdpTunnel init](&v10, "init");
  if ( v2 )
  {
    v3 = dispatch_queue_create("DLWUdpTunnel.queue", 0);
    -[DLWUdpTunnel setQueue:](v2, "setQueue:", v3);
    objc_release(v3);
    v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
    -[DLWUdpTunnel setSockets:](v2, "setSockets:", v5);
    objc_release(v5);
    v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v6);
    -[DLWUdpTunnel setAllowPorts:](v2, "setAllowPorts:", v7);
    objc_release(v7);
    v8 = -[GCDExpiringKeySet initWithCapacity:ttl:](
           objc_alloc(&OBJC_CLASS___GCDExpiringKeySet),
           "initWithCapacity:ttl:",
           256,
           30.0);
    -[DLWUdpTunnel setRejectCache:](v2, "setRejectCache:", v8);
    objc_release(v8);
    -[DLWUdpTunnel setRunning:](v2, "setRunning:", 1);
    -[DLWUdpTunnel setupOptions](v2, "setupOptions");
  }
  return v2;
}