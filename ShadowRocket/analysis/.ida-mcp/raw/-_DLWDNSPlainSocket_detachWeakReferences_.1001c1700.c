// -[DLWDNSPlainSocket detachWeakReferences] @ 0x1001c1700 size=0x88
void __cdecl -[DLWDNSPlainSocket detachWeakReferences](DLWDNSPlainSocket *self, SEL a2)
{
  DLWRelaySocket *v3; // x20
  DLWUdpSocket *v4; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWDNSPlainSocket;
  -[DLWDNSBaseSocket detachWeakReferences](&v5, "detachWeakReferences");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay"));
  -[DLWRelaySocket setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket socket](self, "socket"));
  -[DLWUdpSocket setDelegate:](v4, "setDelegate:", 0);
  objc_release(v4);
}