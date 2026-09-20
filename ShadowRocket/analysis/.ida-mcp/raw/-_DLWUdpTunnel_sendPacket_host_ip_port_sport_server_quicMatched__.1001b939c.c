// -[DLWUdpTunnel sendPacket:host:ip:port:sport:server:quicMatched:] @ 0x1001b939c size=0x3b4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpTunnel sendPacket:host:ip:port:sport:server:quicMatched:](
        DLWUdpTunnel *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        unsigned __int16 a6,
        unsigned __int16 a7,
        id a8,
        bool a9)
{
  __int64 v10; // x23
  __int64 v11; // x24
  id v15; // x19
  id v16; // x20
  id v17; // x22
  id v18; // x23
  NSMutableDictionary *v19; // x28
  DLWRelaySocket *v20; // x25
  OS_dispatch_queue *v21; // x28
  NSMutableDictionary *v22; // x28
  void *v23; // x28
  id v24; // x2
  void *v25; // x27
  NSMutableDictionary *v26; // x28
  DLWLogger *v27; // x21
  void *v28; // x0
  NSMutableDictionary *v29; // x27
  NSMutableDictionary *v30; // x27
  void *v31; // x28
  unsigned __int64 v32; // x21
  __int64 v33; // x0
  void *v34; // x21
  DLWNetworkUsage *v35; // x0
  DLWNetworkUsage *v36; // x24
  NSMutableDictionary *v37; // [xsp+28h] [xbp-68h]
  DLWLogger *v38; // [xsp+30h] [xbp-60h]
  id v39; // [xsp+38h] [xbp-58h]

  v10 = a7;
  v11 = a6;
  v15 = objc_retain(a3);
  v16 = objc_retain(a4);
  v39 = objc_retain(a5);
  v17 = objc_retain(a8);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel relayKeyWithHost:port:sport:](self, "relayKeyWithHost:port:sport:", v16, v11, v10));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  v20 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", v18));
  objc_release(v19);
  if ( v20 )
    goto LABEL_14;
  v21 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
  v20 = objc_retainAutoreleasedReturnValue(
          +[DLWRelaySocket socketWithServer:socketId:delegate:queue:](
            &OBJC_CLASS___DLWRelaySocket,
            "socketWithServer:socketId:delegate:queue:",
            v17,
            v18,
            self,
            v21));
  objc_release(v21);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v22, "setObject:forKeyedSubscript:", v20, v18);
  objc_release(v22);
  v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "udpHeader"));
  -[DLWRelaySocket setUdpPacketHeader:](v20, "setUdpPacketHeader:", v23);
  objc_release(v23);
  -[DLWRelaySocket setQuicMatched:](v20, "setQuicMatched:", a9);
  -[DLWUdpTunnel startIdleTimerIfNeeded](self, "startIdleTimerIfNeeded");
  if ( v39 )
    v24 = v39;
  else
    v24 = v16;
  -[DLWRelaySocket connectToHost:port:](v20, "connectToHost:port:", v24, v11);
  if ( v17 )
  {
    if ( byte_100804E10 )
    {
      v38 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "host"));
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "port"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
      v27 = v38;
      -[DLWLogger log:format:](
        v38,
        "log:format:",
        3,
        CFSTR("udp tunnel create proxy relay => %@:%hu <-> %@:%@ total => %lu"),
        v16,
        v11,
        v37,
        v25,
        -[NSMutableDictionary count](v26, "count"));
      objc_release(v26);
      v28 = v25;
      v29 = v37;
      objc_release(v28);
LABEL_10:
      objc_release(v29);
      objc_release(v27);
    }
  }
  else if ( byte_100804E10 )
  {
    v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
    -[DLWLogger log:format:](
      v27,
      "log:format:",
      3,
      CFSTR("udp tunnel create direct relay => %@:%hu total => %lu"),
      v16,
      v11,
      -[NSMutableDictionary count](v29, "count"));
    goto LABEL_10;
  }
  if ( !-[DLWUdpTunnel cleaning](self, "cleaning") )
  {
    v30 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
    v31 = -[NSMutableDictionary count](v30, "count");
    v32 = -[DLWUdpTunnel maxClients](self, "maxClients");
    objc_release(v30);
    if ( (unsigned __int64)v31 > v32 )
      -[DLWUdpTunnel closeAnySockets](self, "closeAnySockets");
  }
LABEL_14:
  v33 = objc_opt_class(&OBJC_CLASS___DLWUdpRelaySocket);
  if ( (objc_opt_isKindOfClass(v20, v33) & 1) == 0 )
    -[DLWRelaySocket setLastActive:](v20, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "udpPayload"));
  -[DLWRelaySocket writePayload:host:port:](v20, "writePayload:host:port:", v34, v16, v11);
  objc_release(v34);
  v35 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v36 = v35;
  if ( v17 )
    -[DLWNetworkUsage proxy](v35, "proxy");
  else
    -[DLWNetworkUsage direct](v35, "direct");
  objc_release(v36);
  objc_release(v20);
  objc_release(v18);
  objc_release(v17);
  objc_release(v39);
  objc_release(v16);
  objc_release(v15);
}