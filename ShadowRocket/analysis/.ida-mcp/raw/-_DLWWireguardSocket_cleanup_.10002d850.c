// -[DLWWireguardSocket cleanup] @ 0x10002d850
void __cdecl -[DLWWireguardSocket cleanup](DLWWireguardSocket *self, SEL a2)
{
  unsigned int flags; // w9
  DLWDispatchTimer *v4; // x20
  DLWDispatchTimer *v5; // x20
  DLWDispatchTimer *v6; // x20

  flags = self->flags;
  if ( (flags & 4) == 0 )
  {
    self->flags = flags & 0xFFFFFFF8 | 4;
    -[DLWWireguardSocket setHandshakes:](self, "setHandshakes:", 0);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket handshakeTimer](self, "handshakeTimer"));
    -[DLWDispatchTimer stop](v4, "stop");
    objc_release(v4);
    -[DLWWireguardSocket setHandshakeTimer:](self, "setHandshakeTimer:", 0);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket tickTimer](self, "tickTimer"));
    -[DLWDispatchTimer stop](v5, "stop");
    objc_release(v5);
    -[DLWWireguardSocket setTickTimer:](self, "setTickTimer:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket idleTimer](self, "idleTimer"));
    -[DLWDispatchTimer stop](v6, "stop");
    objc_release(v6);
    -[DLWWireguardSocket setIdleTimer:](self, "setIdleTimer:", 0);
    -[DLWWireguardSocket closeSocket](self, "closeSocket");
    -[DLWWireguardSocket closeTunnel](self, "closeTunnel");
  }
}
