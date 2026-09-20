// -[DLWWireguardSocket sendHandshakePacket] @ 0x10002fc88
void __cdecl -[DLWWireguardSocket sendHandshakePacket](DLWWireguardSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x20
  int v5; // w0
  __int64 v6; // x1
  __int64 v7; // x20
  DLWLogger *v8; // x21
  NSString *v9; // x22
  DLWLogger *v10; // x21
  NSString *v11; // x22

  if ( self->tunnel && self->writeBuffer )
  {
    self->flags = self->flags & 0xFFFFFFF6 | 8;
    -[DLWWireguardSocket setHandshakes:](
      self,
      "setHandshakes:",
      (char *)-[DLWWireguardSocket handshakes](self, "handshakes") + 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket idleTimer](self, "idleTimer"));
    -[DLWDispatchTimer startAfter:](v3, "startAfter:", 30000000000LL);
    objc_release(v3);
    if ( !self->awgV3 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket handshakeTimer](self, "handshakeTimer"));
      -[DLWDispatchTimer startAfter:](
        v4,
        "startAfter:",
        1000000000 * -[DLWWireguardSocket handshakes](self, "handshakes"));
      objc_release(v4);
    }
    v5 = wireguard_force_handshake(self->tunnel, self->writeBuffer, 2048);
    v7 = v6;
    if ( v5 == 2 )
    {
      if ( byte_100804E10 == 1 )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v10,
          "log:format:",
          0,
          CFSTR("wireguard <%@> handshake error => %s"),
          v11,
          wireguard_strerror(v7));
        objc_release(v11);
        objc_release(v10);
      }
      -[DLWWireguardSocket closeWithReason:](self, "closeWithReason:", CFSTR("wireguard handshake error"));
    }
    else if ( v5 == 1 )
    {
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("wireguard <%@> handshake initiation"), v9);
        objc_release(v9);
        objc_release(v8);
      }
      -[DLWWireguardSocket sendSocketBuffer:length:](self, "sendSocketBuffer:length:", self->writeBuffer, v7);
    }
    -[DLWWireguardSocket scheduleNextTickPacket](self, "scheduleNextTickPacket");
  }
}
