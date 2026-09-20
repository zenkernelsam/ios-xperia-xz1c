// -[DLWL3UdpRelaySocket dealloc] @ 0x1000b355c size=0x44
void __cdecl -[DLWL3UdpRelaySocket dealloc](DLWL3UdpRelaySocket *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWL3UdpRelaySocket close](self, "close");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWL3UdpRelaySocket;
  -[DLWL3UdpRelaySocket dealloc](&v3, "dealloc");
}