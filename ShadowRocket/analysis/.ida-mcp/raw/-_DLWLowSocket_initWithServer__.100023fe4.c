// -[DLWLowSocket initWithServer:] @ 0x100023fe4 size=0x33c
DLWLowSocket *__cdecl -[DLWLowSocket initWithServer:](DLWLowSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLowSocket *v5; // x20
  GCDLRUCache *v6; // x0
  GCDLRUCache *route; // x8
  GCDLRUCache *v8; // x0
  GCDLRUCache *cache; // x8
  NSMutableSet *v10; // x0
  NSMutableSet *nameservers; // x8
  NSMutableDictionary *v12; // x0
  NSMutableDictionary *smap; // x8
  NSMutableDictionary *v14; // x0
  NSMutableDictionary *queries; // x8
  NSMutableArray *v16; // x0
  NSMutableArray *pendings; // x8
  DLWRuleManager *v18; // x22
  NSString *v19; // x21
  DLWPacketTunnelProvider *v20; // x22
  void *v21; // x23
  void *v22; // x22
  void *v23; // x22
  dispatch_queue_t v24; // x22
  DLWDNSQueryScheduler *v25; // x22
  OS_dispatch_queue *v26; // x23
  DLWDNSQueryScheduler *v27; // x22
  NSObject *v28; // x22
  objc_super v30; // [xsp+0h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v30.receiver = self;
  v30.super_class = (Class)&OBJC_CLASS___DLWLowSocket;
  v5 = -[DLWLowSocket init](&v30, "init");
  if ( v5 )
  {
    v6 = -[GCDLRUCache initWithCapacity:](objc_alloc(&OBJC_CLASS___GCDLRUCache), "initWithCapacity:", 64);
    route = v5->_route;
    v5->_route = v6;
    objc_release(route);
    v8 = -[GCDLRUCache initWithCapacity:](objc_alloc(&OBJC_CLASS___GCDLRUCache), "initWithCapacity:", 64);
    cache = v5->_cache;
    v5->_cache = v8;
    objc_release(cache);
    v10 = objc_retainAutoreleasedReturnValue(+[NSMutableSet setWithCapacity:](&OBJC_CLASS___NSMutableSet, "setWithCapacity:", 2));
    nameservers = v5->_nameservers;
    v5->_nameservers = v10;
    objc_release(nameservers);
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSMutableDictionary dictionaryWithCapacity:](
              &OBJC_CLASS___NSMutableDictionary,
              "dictionaryWithCapacity:",
              16));
    smap = v5->_smap;
    v5->_smap = v12;
    objc_release(smap);
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSMutableDictionary dictionaryWithCapacity:](
              &OBJC_CLASS___NSMutableDictionary,
              "dictionaryWithCapacity:",
              8));
    queries = v5->_queries;
    v5->_queries = v14;
    objc_release(queries);
    v16 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 8));
    pendings = v5->_pendings;
    v5->_pendings = v16;
    objc_release(pendings);
    v5->local_ip.addr = *(_DWORD *)(sub_100045F34() + 8);
    inet_pton(30, (const char *)objc_msgSend(CFSTR("fd00:1234:ffff::10"), "UTF8String"), &v5->local_ip6);
    v18 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager IPv6VIF](v18, "IPv6VIF"));
    objc_release(v18);
    if ( -[NSString isEqualToString:](v19, "isEqualToString:", CFSTR("off")) )
    {
      v5->_lwipRawSocketEnabled = 1;
    }
    else if ( (unsigned int)sub_10051E77C(2, 14, 0, 0) )
    {
      v20 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider protocolConfiguration](v20, "protocolConfiguration"));
      objc_release(v20);
      v5->_lwipRawSocketEnabled = (unsigned __int8)objc_msgSend(v21, "includeAllNetworks");
      objc_release(v21);
    }
    -[DLWLowSocket setServer:](v5, "setServer:", v4);
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    -[DLWLowSocket setServerHash:](v5, "setServerHash:", objc_msgSend(v22, "hash"));
    objc_release(v22);
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "localizedDescription"));
    -[DLWLowSocket setUuid:](v5, "setUuid:", v23);
    objc_release(v23);
    v24 = dispatch_queue_create("DLWLowSocket.queue", 0);
    -[DLWLowSocket setQueue:](v5, "setQueue:", v24);
    objc_release(v24);
    v25 = objc_alloc(&OBJC_CLASS___DLWDNSQueryScheduler);
    v26 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](v5, "queue"));
    v27 = -[DLWDNSQueryScheduler initWithQueue:](v25, "initWithQueue:", v26);
    -[DLWLowSocket setQueryScheduler:](v5, "setQueryScheduler:", v27);
    objc_release(v27);
    objc_release(v26);
    v5->IsOnTargetQueueKey = &v5->IsOnTargetQueueKey;
    v28 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](v5, "queue"));
    dispatch_queue_set_specific(v28, v5->IsOnTargetQueueKey, v5, 0);
    objc_release(v28);
    objc_release(v19);
  }
  objc_release(v4);
  return v5;
}