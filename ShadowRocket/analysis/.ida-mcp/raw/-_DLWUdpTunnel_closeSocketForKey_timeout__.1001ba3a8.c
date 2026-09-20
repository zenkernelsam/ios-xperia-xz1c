// -[DLWUdpTunnel closeSocketForKey:timeout:] @ 0x1001ba3a8 size=0x188
void __cdecl -[DLWUdpTunnel closeSocketForKey:timeout:](DLWUdpTunnel *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w23
  id v6; // x19
  NSMutableDictionary *v7; // x22
  void *v8; // x21
  void *v9; // x0
  void *v10; // x22
  DLWLogger *v11; // x23
  NSMutableDictionary *v12; // x24
  NSMutableDictionary *v13; // x23

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "udpPacketHeader"));
    v10 = v9;
    if ( v4 && v9 )
      -[DLWUdpTunnel rejectPacket:type:](self, "rejectPacket:type:", v9, 1);
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        3,
        CFSTR("udp tunnel close socket => %@ total => %lu transmit => %llu receive => %llu"),
        v6,
        -[NSMutableDictionary count](v12, "count"),
        objc_msgSend(v8, "transmit"),
        objc_msgSend(v8, "receive"));
      objc_release(v12);
      objc_release(v11);
    }
    objc_msgSend(v8, "close");
    v13 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
    -[NSMutableDictionary removeObjectForKey:](v13, "removeObjectForKey:", v6);
    objc_release(v13);
    -[DLWUdpTunnel stopIdleTimerIfNeeded](self, "stopIdleTimerIfNeeded");
    objc_release(v10);
  }
  else
  {
    -[DLWUdpTunnel stopIdleTimerIfNeeded](self, "stopIdleTimerIfNeeded");
  }
  objc_release(v8);
  objc_release(v6);
}