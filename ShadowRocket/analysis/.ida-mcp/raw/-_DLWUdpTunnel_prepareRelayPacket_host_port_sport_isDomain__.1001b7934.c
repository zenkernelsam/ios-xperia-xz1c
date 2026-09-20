// -[DLWUdpTunnel prepareRelayPacket:host:port:sport:isDomain:] @ 0x1001b7934 size=0x264
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpTunnel prepareRelayPacket:host:port:sport:isDomain:](
        DLWUdpTunnel *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        unsigned __int16 a6,
        bool a7)
{
  _BOOL8 v7; // x23
  __int64 v8; // x25
  __int64 v9; // x24
  id v12; // x19
  id v13; // x20
  id v14; // x21
  NSMutableDictionary *v15; // x26
  void *v16; // x27
  NSMutableDictionary *v17; // x22
  DLWUdpRuleMeta *v18; // x25
  DLWUdpRuleMeta *v19; // x0
  GCDExpiringKeySet *v20; // x26
  unsigned int v21; // w27
  DLWNetworkUsage *v22; // x23
  DLWUdpRuleMeta *v23; // x26
  OS_dispatch_queue *v24; // x27
  DLWUdpRuleMeta *v25; // x23
  DLWUdpRuleMeta *v26; // x23
  _QWORD v27[4]; // [xsp+0h] [xbp-90h] BYREF
  id v28; // [xsp+20h] [xbp-70h]
  DLWUdpTunnel *v29; // [xsp+28h] [xbp-68h]
  id v30; // [xsp+30h] [xbp-60h]
  id v31; // [xsp+38h] [xbp-58h]

  v7 = a7;
  v8 = a6;
  v9 = a5;
  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel relayKeyWithHost:port:sport:](self, "relayKeyWithHost:port:sport:", v13, v9, v8));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v14));
  objc_release(v16);
  objc_release(v15);
  if ( v16 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
    v18 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v17, "objectForKeyedSubscript:", v14));
    objc_release(v17);
    -[DLWUdpRuleMeta writePacket:host:port:isDomain:](v18, "writePacket:host:port:isDomain:", v12, v13, v9, v7);
    v19 = v18;
LABEL_6:
    objc_release(v19);
    goto LABEL_7;
  }
  v20 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel rejectCache](self, "rejectCache"));
  v21 = -[GCDExpiringKeySet containsKey:](v20, "containsKey:", v14);
  objc_release(v20);
  if ( !v21 )
  {
    v23 = objc_alloc(&OBJC_CLASS___DLWUdpRuleMeta);
    v24 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
    v25 = -[DLWUdpRuleMeta initWithDestination:port:sport:isDomain:packet:queue:](
            v23,
            "initWithDestination:port:sport:isDomain:packet:queue:",
            v13,
            v9,
            v8,
            v7,
            v12,
            v24);
    objc_release(v24);
    v27[0] = _NSConcreteStackBlock;
    v27[1] = 3254779904LL;
    v27[2] = sub_1001B7B98;
    v27[3] = &unk_10071D958;
    v28 = v25;
    v29 = self;
    v30 = objc_retain(v12);
    v31 = objc_retain(v13);
    v26 = objc_retain(v25);
    -[DLWUdpTunnel asyncMatchRuleWithMeta:block:](self, "asyncMatchRuleWithMeta:block:", v26, v27);
    objc_release(v31);
    objc_release(v30);
    objc_release(v28);
    v19 = v26;
    goto LABEL_6;
  }
  v22 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage reject](v22, "reject");
  objc_release(v22);
  -[DLWUdpTunnel rejectPacket:type:](self, "rejectPacket:type:", v12, 0);
LABEL_7:
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
}