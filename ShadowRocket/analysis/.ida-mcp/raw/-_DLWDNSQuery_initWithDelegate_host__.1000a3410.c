// -[DLWDNSQuery initWithDelegate:host:] @ 0x1000a3410
DLWDNSQuery *__cdecl -[DLWDNSQuery initWithDelegate:host:](DLWDNSQuery *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWDNSQuery *v8; // x0
  DLWDNSQuery *v9; // x21
  int v10; // w9
  unsigned __int16 v11; // w22
  unsigned int v12; // w11
  __int64 v13; // x1
  void *v14; // x22
  objc_super v16; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWDNSQuery;
  v8 = -[DLWDNSQuery init](&v16, "init");
  v9 = v8;
  if ( v8 )
  {
    do
    {
      v10 = __ldxr((unsigned int *)&dword_100801528);
      v11 = v10 + 2;
    }
    while ( __stxr(v10 + 2, (unsigned int *)&dword_100801528) );
    if ( v10 >= 65534 )
    {
      do
        v12 = __ldxr((unsigned int *)&dword_100801528);
      while ( __stxr(v12 - v10, (unsigned int *)&dword_100801528) );
      v11 = v12 - v10;
    }
    -[DLWDNSQuery setQueryId:](v8, "setQueryId:", (unsigned __int16)(v11 - 1));
    -[DLWDNSQuery setOtherId:](v9, "setOtherId:", v11);
    -[DLWDNSQuery setResolve:](v9, "setResolve:", 1);
    -[DLWDNSQuery setCount:](v9, "setCount:", 0);
    -[DLWDNSQuery setSince:](v9, "setSince:", CFAbsoluteTimeGetCurrent());
    -[DLWDNSQuery setDelegate:](v9, "setDelegate:", v6);
    -[DLWDNSQuery setHost:](v9, "setHost:", v7);
    -[DLWDNSQuery setSupportsIPv4:](v9, "setSupportsIPv4:", objc_msgSend(v6, "supportsIPv4"));
    -[DLWDNSQuery setSupportsIPv6:](v9, "setSupportsIPv6:", objc_msgSend(v6, "supportsIPv6"));
    -[DLWDNSQuery setPreferIPv6:](v9, "setPreferIPv6:", objc_msgSend(v6, "preferIPv6"));
    v14 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSResult, v13);
    -[DLWDNSQuery setDnsResult:](v9, "setDnsResult:", v14);
    objc_release(v14);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
