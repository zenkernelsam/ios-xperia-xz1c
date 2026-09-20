// -[DLWMieruSession performInvalidate] @ 0x10009b8e0 size=0x14c
void __cdecl -[DLWMieruSession performInvalidate](DLWMieruSession *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWChainSocket *v4; // x20
  DLWDispatchUDPSocket *v5; // x20
  DLWDispatchUDPSocket *v6; // x20
  DLWDispatchTimer *v7; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWMieruSession;
  -[DLWMuxSession performInvalidate](&v8, "performInvalidate");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
    -[DLWMieruSession setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v4, "setDelegate:", 0);
    -[DLWChainSocket teardown](v4, "teardown");
    objc_release(v4);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
    -[DLWMieruSession setUdpSocket:](self, "setUdpSocket:", 0);
    -[DLWDispatchUDPSocket setDelegate:](v6, "setDelegate:", 0);
    objc_release(v6);
  }
  -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPatternWriteTimer](self, "trafficPatternWriteTimer"));
  -[DLWDispatchTimer stop](v7, "stop");
  objc_release(v7);
  -[DLWMieruSession setTrafficPatternWriteTimer:](self, "setTrafficPatternWriteTimer:", 0);
  -[DLWMieruSession setTrafficPatternPendingWire:](self, "setTrafficPatternPendingWire:", 0);
  -[DLWMieruSession setTrafficPatternPendingOffset:](self, "setTrafficPatternPendingOffset:", 0);
  -[DLWMieruSession setTrafficPatternPendingStreamId:](self, "setTrafficPatternPendingStreamId:", 0);
  -[DLWMieruSession setTrafficPatternPendingCompletionDelayed:](self, "setTrafficPatternPendingCompletionDelayed:", 0);
}