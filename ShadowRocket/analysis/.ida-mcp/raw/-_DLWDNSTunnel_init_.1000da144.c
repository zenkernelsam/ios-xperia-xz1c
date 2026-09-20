// -[DLWDNSTunnel init] @ 0x1000da144 size=0x268
DLWDNSTunnel *__cdecl -[DLWDNSTunnel init](DLWDNSTunnel *self, SEL a2)
{
  __int64 v2; // x1
  DLWDNSTunnel *v3; // x19
  void *v4; // x20
  __int64 v5; // x1
  void *v6; // x20
  __int64 v7; // x1
  void *v8; // x20
  __int64 v9; // x1
  void *v10; // x20
  __int64 v11; // x1
  void *v12; // x20
  __int64 v13; // x1
  void *v14; // x20
  __int64 v15; // x1
  void *v16; // x20
  NSMutableDictionary *v17; // x20
  dispatch_queue_t v18; // x20
  DLWDNSQueryScheduler *v19; // x20
  OS_dispatch_queue *v20; // x21
  DLWDNSQueryScheduler *v21; // x20
  DLWDNSIPv6Probe *v22; // x20
  OS_dispatch_queue *v23; // x21
  DLWDNSIPv6Probe *v24; // x20
  NSObject *v25; // x20
  objc_super v27; // [xsp+0h] [xbp-30h] BYREF

  v27.receiver = self;
  v27.super_class = (Class)&OBJC_CLASS___DLWDNSTunnel;
  v3 = -[DLWDNSTunnel init](&v27, "init");
  if ( v3 )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___DLWSentinel, v2);
    -[DLWDNSTunnel setSentinel:](v3, "setSentinel:", v4);
    objc_release(v4);
    v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v5);
    -[DLWDNSTunnel setDnsSockets:](v3, "setDnsSockets:", v6);
    objc_release(v6);
    v8 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v7);
    -[DLWDNSTunnel setAlterServers:](v3, "setAlterServers:", v8);
    objc_release(v8);
    v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v9);
    -[DLWDNSTunnel setSystemServers:](v3, "setSystemServers:", v10);
    objc_release(v10);
    v12 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v11);
    -[DLWDNSTunnel setDirectServers:](v3, "setDirectServers:", v12);
    objc_release(v12);
    v14 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v13);
    -[DLWDNSTunnel setAssignServers:](v3, "setAssignServers:", v14);
    objc_release(v14);
    v16 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v15);
    -[DLWDNSTunnel setFallbackServers:](v3, "setFallbackServers:", v16);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSMutableDictionary dictionaryWithCapacity:](
              &OBJC_CLASS___NSMutableDictionary,
              "dictionaryWithCapacity:",
              64));
    -[DLWDNSTunnel setQueries:](v3, "setQueries:", v17);
    objc_release(v17);
    v18 = dispatch_queue_create("DLWDNSTunnel.queue", 0);
    -[DLWDNSTunnel setQueue:](v3, "setQueue:", v18);
    objc_release(v18);
    v19 = objc_alloc(&OBJC_CLASS___DLWDNSQueryScheduler);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](v3, "queue"));
    v21 = -[DLWDNSQueryScheduler initWithQueue:](v19, "initWithQueue:", v20);
    -[DLWDNSTunnel setQueryScheduler:](v3, "setQueryScheduler:", v21);
    objc_release(v21);
    objc_release(v20);
    v22 = objc_alloc(&OBJC_CLASS___DLWDNSIPv6Probe);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](v3, "queue"));
    v24 = -[DLWDNSIPv6Probe initWithQueue:queryDelegate:](v22, "initWithQueue:queryDelegate:", v23, v3);
    -[DLWDNSTunnel setIpv6Probe:](v3, "setIpv6Probe:", v24);
    objc_release(v24);
    objc_release(v23);
    v3->IsOnSocketQueueOrTargetQueueKey = &v3->IsOnSocketQueueOrTargetQueueKey;
    v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](v3, "queue"));
    dispatch_queue_set_specific(v25, v3->IsOnSocketQueueOrTargetQueueKey, v3, 0);
    objc_release(v25);
  }
  return v3;
}