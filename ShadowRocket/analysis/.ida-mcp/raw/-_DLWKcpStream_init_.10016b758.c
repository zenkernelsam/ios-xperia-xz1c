// -[DLWKcpStream init] @ 0x10016b758
DLWKcpStream *__cdecl -[DLWKcpStream init](DLWKcpStream *self, SEL a2)
{
  DLWKcpStream *v2; // x0
  DLWKcpStream *v3; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWKcpStream;
  v2 = -[DLWKcpStream init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWKcpStream setPeerWindow:](v2, "setPeerWindow:", 0x40000);
  return v3;
}
