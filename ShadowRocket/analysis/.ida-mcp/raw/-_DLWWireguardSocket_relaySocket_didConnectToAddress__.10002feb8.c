// -[DLWWireguardSocket relaySocket:didConnectToAddress:] @ 0x10002feb8
void __cdecl -[DLWWireguardSocket relaySocket:didConnectToAddress:](DLWWireguardSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  NSString *v9; // x23

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( self->tunnel && (self->flags & 4) == 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("wireguard <%@> did start"), v9);
      objc_release(v9);
      objc_release(v8);
    }
    -[DLWWireguardSocket setupTimer](self, "setupTimer");
    if ( (self->flags & 8) == 0 )
      -[DLWWireguardSocket sendHandshakePacket](self, "sendHandshakePacket");
  }
  objc_release(v7);
  objc_release(v6);
}
