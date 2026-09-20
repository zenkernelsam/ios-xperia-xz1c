// -[DLWDNSTunnel dealloc] @ 0x1000da3ac size=0xa4
void __cdecl -[DLWDNSTunnel dealloc](DLWDNSTunnel *self, SEL a2)
{
  DLWDNSIPv6Probe *v3; // x20
  DLWDNSQueryScheduler *v4; // x20
  NSMutableDictionary *v5; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel ipv6Probe](self, "ipv6Probe"));
  -[DLWDNSIPv6Probe cancel](v3, "cancel");
  objc_release(v3);
  -[DLWDNSTunnel removeAllSockets](self, "removeAllSockets");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queryScheduler](self, "queryScheduler"));
  -[DLWDNSQueryScheduler removeAllQueries](v4, "removeAllQueries");
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWDNSTunnel;
  -[DLWDNSTunnel dealloc](&v6, "dealloc");
}