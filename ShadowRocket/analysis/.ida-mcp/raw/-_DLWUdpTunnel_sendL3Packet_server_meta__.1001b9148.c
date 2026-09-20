// -[DLWUdpTunnel sendL3Packet:server:meta:] @ 0x1001b9148 size=0x254
void __cdecl -[DLWUdpTunnel sendL3Packet:server:meta:](DLWUdpTunnel *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  void *v11; // x24
  id v12; // x22
  NSMutableDictionary *v13; // x25
  DLWL3PacketRelaySocket *v14; // x24
  DLWL3PacketRelaySocket *v15; // x24
  OS_dispatch_queue *v16; // x25
  void *v17; // x25
  NSMutableDictionary *v18; // x25
  NSMutableDictionary *v19; // x25
  void *v20; // x26
  unsigned __int64 v21; // x27
  void *v22; // x23

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "host"));
  v12 = objc_retainAutoreleasedReturnValue(
          -[DLWUdpTunnel relayKeyWithHost:port:sport:](
            self,
            "relayKeyWithHost:port:sport:",
            v11,
            objc_msgSend(v10, "port"),
            objc_msgSend(v10, "sport")));
  objc_release(v11);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  v14 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", v12));
  objc_release(v13);
  if ( !v14 )
  {
    v15 = objc_alloc(&OBJC_CLASS___DLWL3PacketRelaySocket);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
    v14 = -[DLWL3PacketRelaySocket initWithServer:socketId:delegate:queue:](
            v15,
            "initWithServer:socketId:delegate:queue:",
            v9,
            v12,
            self,
            v16);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "udpHeader"));
    -[DLWRelaySocket setUdpPacketHeader:](v14, "setUdpPacketHeader:", v17);
    objc_release(v17);
    -[DLWRelaySocket setQuicMatched:](v14, "setQuicMatched:", objc_msgSend(v10, "quicMatched"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v18, "setObject:forKeyedSubscript:", v14, v12);
    objc_release(v18);
    -[DLWUdpTunnel startIdleTimerIfNeeded](self, "startIdleTimerIfNeeded");
    if ( !-[DLWUdpTunnel cleaning](self, "cleaning") )
    {
      v19 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
      v20 = -[NSMutableDictionary count](v19, "count");
      v21 = -[DLWUdpTunnel maxClients](self, "maxClients");
      objc_release(v19);
      if ( (unsigned __int64)v20 > v21 )
        -[DLWUdpTunnel closeAnySockets](self, "closeAnySockets");
    }
  }
  v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "host"));
  -[DLWL3PacketRelaySocket writePacket:host:port:isDomain:](
    v14,
    "writePacket:host:port:isDomain:",
    v8,
    v22,
    objc_msgSend(v10, "port"),
    objc_msgSend(v10, "isDomain"));
  objc_release(v22);
  objc_release(v14);
  objc_release(v12);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}