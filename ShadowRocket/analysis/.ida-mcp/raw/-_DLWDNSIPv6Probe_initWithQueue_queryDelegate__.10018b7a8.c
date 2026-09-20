// -[DLWDNSIPv6Probe initWithQueue:queryDelegate:] @ 0x10018b7a8
DLWDNSIPv6Probe *__cdecl -[DLWDNSIPv6Probe initWithQueue:queryDelegate:](DLWDNSIPv6Probe *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWDNSIPv6Probe *v8; // x0
  DLWDNSIPv6Probe *v9; // x21
  NSMutableArray *v10; // x22
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWDNSIPv6Probe;
  v8 = -[DLWDNSIPv6Probe init](&v12, "init");
  v9 = v8;
  if ( v8 )
  {
    -[DLWDNSIPv6Probe setQueue:](v8, "setQueue:", v6);
    -[DLWDNSIPv6Probe setQueryDelegate:](v9, "setQueryDelegate:", v7);
    v10 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 2));
    -[DLWDNSIPv6Probe setCompletions:](v9, "setCompletions:", v10);
    objc_release(v10);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
