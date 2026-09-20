// -[DLWMkcpConfig init] @ 0x10044b6d0
DLWMkcpConfig *__cdecl -[DLWMkcpConfig init](DLWMkcpConfig *self, SEL a2)
{
  DLWMkcpConfig *v2; // x0
  DLWMkcpConfig *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpConfig;
  v2 = -[DLWMkcpConfig init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWMkcpConfig setMtu:](v2, "setMtu:", 1350);
    -[DLWMkcpConfig setTti:](v3, "setTti:", 50);
    -[DLWMkcpConfig setUplinkCapacity:](v3, "setUplinkCapacity:", 5);
    -[DLWMkcpConfig setDownlinkCapacity:](v3, "setDownlinkCapacity:", 20);
    -[DLWMkcpConfig setWriteBuffer:](v3, "setWriteBuffer:", 0x200000);
    -[DLWMkcpConfig setReadBuffer:](v3, "setReadBuffer:", 0x200000);
  }
  return v3;
}
