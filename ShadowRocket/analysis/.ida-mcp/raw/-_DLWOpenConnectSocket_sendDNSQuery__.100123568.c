// -[DLWOpenConnectSocket sendDNSQuery:] @ 0x100123568
void __cdecl -[DLWOpenConnectSocket sendDNSQuery:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v4; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  objc_msgSend(v4, "setSupportsIPv4:", -[DLWLowSocket supportsIPv4](self, "supportsIPv4"));
  objc_msgSend(v4, "setSupportsIPv6:", -[DLWLowSocket supportsIPv6](self, "supportsIPv6"));
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWOpenConnectSocket;
  -[DLWLowSocket sendDNSQuery:](&v5, "sendDNSQuery:", v4);
  objc_release(v4);
}
