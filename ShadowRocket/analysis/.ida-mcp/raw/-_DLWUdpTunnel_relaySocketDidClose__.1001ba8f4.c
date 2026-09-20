// -[DLWUdpTunnel relaySocketDidClose:] @ 0x1001ba8f4 size=0x154
void __cdecl -[DLWUdpTunnel relaySocketDidClose:](DLWUdpTunnel *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  void *v6; // x21
  DLWLogger *v7; // x22
  NSMutableDictionary *v8; // x23
  void *v9; // x22
  NSMutableDictionary *v10; // x23

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "socketId"));
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("udp tunnel did close socket => %@ total => %lu transmit => %llu receive => %llu"),
        v6,
        -[NSMutableDictionary count](v8, "count"),
        objc_msgSend(v5, "transmit"),
        objc_msgSend(v5, "receive"));
      objc_release(v8);
      objc_release(v7);
    }
    if ( v6 )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "udpPacketHeader"));
      if ( v9 )
        -[DLWUdpTunnel rejectPacket:type:](self, "rejectPacket:type:", v9, 1);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
      -[NSMutableDictionary removeObjectForKey:](v10, "removeObjectForKey:", v6);
      objc_release(v10);
      -[DLWUdpTunnel stopIdleTimerIfNeeded](self, "stopIdleTimerIfNeeded");
      objc_release(v9);
    }
    objc_release(v6);
  }
  objc_release(v5);
}