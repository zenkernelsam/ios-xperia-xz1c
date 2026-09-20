// -[DLWDNSPlainSocket txPackets] @ 0x1001c2600 size=0x84
unsigned __int64 __cdecl -[DLWDNSPlainSocket txPackets](DLWDNSPlainSocket *self, SEL a2)
{
  DLWRelaySocket *v3; // x20
  DLWUdpSocket *v5; // x19
  unsigned __int64 v6; // x20
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay"));
  objc_release(v3);
  if ( v3 )
  {
    v7.receiver = self;
    v7.super_class = (Class)&OBJC_CLASS___DLWDNSPlainSocket;
    return -[DLWDNSBaseSocket txPackets](&v7, "txPackets");
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket socket](self, "socket"));
    v6 = -[DLWUdpSocket txPackets](v5, "txPackets");
    objc_release(v5);
    return v6;
  }
}