// -[DLWWireguardSocket closeWithReason:] @ 0x10002f3a0
void __cdecl -[DLWWireguardSocket closeWithReason:](DLWWireguardSocket *self, SEL a2, id a3)
{
  id v4; // x21
  DLWLogger *v5; // x20
  NSString *v6; // x22
  DLWDispatchTimer *v7; // x20
  DLWDispatchTimer *v8; // x20
  DLWDispatchTimer *v9; // x20

  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retain(a3);
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("wireguard <%@> close reason => %@"), v6, v4);
    objc_release(v4);
    objc_release(v6);
    objc_release(v5);
  }
  self->flags &= 0xFFFFFFFC;
  -[DLWWireguardSocket setHandshakes:](self, "setHandshakes:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket idleTimer](self, "idleTimer"));
  -[DLWDispatchTimer stop](v7, "stop");
  objc_release(v7);
  -[DLWWireguardSocket setIdleTimer:](self, "setIdleTimer:", 0);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket tickTimer](self, "tickTimer"));
  -[DLWDispatchTimer stop](v8, "stop");
  objc_release(v8);
  -[DLWWireguardSocket setTickTimer:](self, "setTickTimer:", 0);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket handshakeTimer](self, "handshakeTimer"));
  -[DLWDispatchTimer stop](v9, "stop");
  objc_release(v9);
  -[DLWWireguardSocket setHandshakeTimer:](self, "setHandshakeTimer:", 0);
  -[DLWWireguardSocket closeSocket](self, "closeSocket");
  -[DLWWireguardSocket closeTunnel](self, "closeTunnel");
  -[DLWLowSocket resetPendingPackets](self, "resetPendingPackets");
}
