// -[DLWProxyTunnel init] @ 0x1000af600 size=0x130
DLWProxyTunnel *__cdecl -[DLWProxyTunnel init](DLWProxyTunnel *self, SEL a2)
{
  DLWProxyTunnel *v2; // x19
  NSMutableDictionary *v3; // x20
  NSMutableSet *v4; // x20
  NSMutableDictionary *v5; // x20
  NSMutableSet *v6; // x20
  dispatch_queue_t v7; // x20
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWProxyTunnel;
  v2 = -[DLWProxyTunnel init](&v9, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             2));
    -[DLWProxyTunnel setSockets:](v2, "setSockets:", v3);
    objc_release(v3);
    v4 = objc_retainAutoreleasedReturnValue(+[NSMutableSet setWithCapacity:](&OBJC_CLASS___NSMutableSet, "setWithCapacity:", 2));
    -[DLWProxyTunnel setClosingSockets:](v2, "setClosingSockets:", v4);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             32));
    -[DLWProxyTunnel setStreams:](v2, "setStreams:", v5);
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableSet setWithCapacity:](&OBJC_CLASS___NSMutableSet, "setWithCapacity:", 5));
    -[DLWProxyTunnel setClients:](v2, "setClients:", v6);
    objc_release(v6);
    v7 = dispatch_queue_create("DLWProxyTunnel.queue", 0);
    -[DLWProxyTunnel setQueue:](v2, "setQueue:", v7);
    objc_release(v7);
  }
  return v2;
}