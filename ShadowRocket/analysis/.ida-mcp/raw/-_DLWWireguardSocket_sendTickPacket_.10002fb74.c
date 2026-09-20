// -[DLWWireguardSocket sendTickPacket] @ 0x10002fb74
void __cdecl -[DLWWireguardSocket sendTickPacket](DLWWireguardSocket *self, SEL a2)
{
  int v3; // w0
  __int64 v4; // x1
  __int64 v5; // x20
  DLWLogger *v6; // x21
  NSString *v7; // x22

  if ( self->tunnel && self->writeBuffer )
  {
    v3 = wireguard_tick();
    v5 = v4;
    if ( v3 == 2 )
    {
      if ( byte_100804E10 == 1 )
      {
        v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v6,
          "log:format:",
          0,
          CFSTR("wireguard <%@> tick error => %s"),
          v7,
          wireguard_strerror(v5));
        objc_release(v7);
        objc_release(v6);
      }
      -[DLWWireguardSocket closeWithReason:](self, "closeWithReason:", CFSTR("tick error"));
    }
    else if ( v3 == 1 )
    {
      -[DLWWireguardSocket sendSocketBuffer:length:](self, "sendSocketBuffer:length:", self->writeBuffer, v4);
    }
    -[DLWWireguardSocket scheduleNextTickPacket](self, "scheduleNextTickPacket");
  }
}
