// -[DLWUdpTunnel rejectRelayPacket:meta:result:reason:] @ 0x1001b87dc size=0x1e0
void __cdecl -[DLWUdpTunnel rejectRelayPacket:meta:result:reason:](
        DLWUdpTunnel *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x22
  id v13; // x23
  DLWLogger *v14; // x24
  void *v15; // x25
  DLWNetworkUsage *v16; // x24
  GCDExpiringKeySet *v17; // x24
  void *v18; // x25
  id v19; // x26

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = objc_retain(a6);
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "host"));
    -[DLWLogger log:format:](
      v14,
      "log:format:",
      3,
      CFSTR("udp tunnel packet %@:%hu %@"),
      v15,
      objc_msgSend(v11, "port"),
      v13);
    objc_release(v15);
    objc_release(v14);
  }
  v16 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage reject](v16, "reject");
  objc_release(v16);
  -[DLWUdpTunnel rejectPacket:type:](self, "rejectPacket:type:", v10, 0);
  if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("rule reject")) )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel rejectCache](self, "rejectCache"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "host"));
    v19 = objc_retainAutoreleasedReturnValue(
            -[DLWUdpTunnel relayKeyWithHost:port:sport:](
              self,
              "relayKeyWithHost:port:sport:",
              v18,
              objc_msgSend(v11, "port"),
              objc_msgSend(v11, "sport")));
    -[GCDExpiringKeySet addKey:](v17, "addKey:", v19);
    objc_release(v19);
    objc_release(v18);
    objc_release(v17);
  }
  -[DLWUdpTunnel logRelayResultWithMeta:result:](self, "logRelayResultWithMeta:result:", v11, v12);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}