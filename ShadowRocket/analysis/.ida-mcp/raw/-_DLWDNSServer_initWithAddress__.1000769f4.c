// -[DLWDNSServer initWithAddress:] @ 0x1000769f4
DLWDNSServer *__cdecl -[DLWDNSServer initWithAddress:](DLWDNSServer *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSServer *v5; // x0
  DLWDNSServer *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWDNSServer;
  v5 = -[DLWDNSServer init](&v8, "init");
  v6 = v5;
  if ( v5 )
    -[DLWDNSServer parseAddress:](v5, "parseAddress:", v4);
  objc_release(v4);
  return v6;
}
