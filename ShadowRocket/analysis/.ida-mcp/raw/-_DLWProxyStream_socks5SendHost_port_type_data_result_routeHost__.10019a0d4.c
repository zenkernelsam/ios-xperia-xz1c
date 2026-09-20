// -[DLWProxyStream socks5SendHost:port:type:data:result:routeHost:] @ 0x10019a0d4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWProxyStream socks5SendHost:port:type:data:result:routeHost:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned __int8 a5,
        id a6,
        id a7,
        id a8)
{
  __int64 v11; // x28
  id v13; // x19
  id v14; // x24
  id v15; // x21
  id v16; // x22
  DLWTailscaleTunnel *v17; // x26
  id v18; // x25
  _BOOL8 v19; // x20
  id v20; // x27
  DLWLogger *v21; // x25
  NSNumber *v22; // x26
  DLWNetworkUsage *v23; // x0
  DLWNetworkUsage *v24; // x25
  DLWTailscaleTunnel *v25; // x26
  void *v26; // x25
  DLWLogger *v27; // x27
  __int64 v28; // x20
  int v29; // w24
  __int64 v30; // x21
  NSString *v31; // x28
  NSMutableDictionary *v32; // x20
  DLWRelaySocket *v33; // x26
  int v34; // w8
  DLWLogger *v35; // x20
  NSNumber *v36; // x26
  OS_dispatch_queue *v37; // x22
  NSNumber *v38; // x20
  NSMutableDictionary *v39; // x20
  id v40; // x2
  GCDAsyncUdpSocket *v41; // x20
  DLWLogger *v42; // x20
  NSNumber *v43; // x22
  GCDAsyncUdpSocket *v44; // x20
  void *v45; // x26
  const __CFString *v46; // x0
  __CFString *v47; // x28
  const __CFString *v48; // x8
  DLWLogger *v49; // x26
  NSNumber *v50; // x27
  __CFString *v51; // [xsp+38h] [xbp-78h]
  id v52; // [xsp+40h] [xbp-70h]
  unsigned int v53; // [xsp+4Ch] [xbp-64h]
  NSNumber *v54; // [xsp+50h] [xbp-60h]
  id v55; // [xsp+50h] [xbp-60h]
  id v56; // [xsp+58h] [xbp-58h]

  v53 = a5;
  v11 = a4;
  v13 = objc_retain(a3);
  v14 = objc_retain(a6);
  v15 = objc_retain(a7);
  v16 = objc_retain(a8);
  v17 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routingServerForHost:](v17, "routingServerForHost:", v16));
  objc_release(v17);
  if ( v18 )
  {
    v19 = 0;
LABEL_3:
    v20 = objc_retain(v18);
    if ( byte_100804E10 == 1 )
    {
      v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v21,
        "log:format:",
        3,
        CFSTR("proxy stream <%@> tailscale socks5 udp relay => %@:%hu route => %@ exit-node => %d"),
        v22,
        v13,
        v11,
        v16,
        v19);
      objc_release(v22);
      objc_release(v21);
    }
    v23 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    v24 = v23;
    v56 = v14;
    if ( v19 )
      -[DLWNetworkUsage proxy](v23, "proxy");
    else
      -[DLWNetworkUsage direct](v23, "direct");
    objc_release(v24);
    v55 = v15;
    objc_msgSend(v15, "isTailscale");
    v29 = 0;
    v26 = v20;
LABEL_15:
    v30 = v11;
    v31 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v13, v11));
    v32 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream relaySockets](self, "relaySockets"));
    v33 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v32, "objectForKeyedSubscript:", v31));
    objc_release(v32);
    if ( !v33 )
    {
      if ( v26 )
        v34 = v29;
      else
        v34 = 0;
      v52 = v16;
      if ( v34 == 1 && ((unsigned int)objc_msgSend(v26, "supportsFinalRelay") & 1) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v36 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v35,
            "log:format:",
            3,
            CFSTR("proxy stream <%@> socks5 relay does not support relay => %@:%hu"),
            v36,
            v13,
            v30);
          objc_release(v36);
          objc_release(v35);
        }
        objc_release(v26);
        v26 = 0;
      }
      v37 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
      v33 = objc_retainAutoreleasedReturnValue(
              +[DLWRelaySocket socketWithServer:socketId:delegate:queue:](
                &OBJC_CLASS___DLWRelaySocket,
                "socketWithServer:socketId:delegate:queue:",
                v26,
                v31,
                self,
                v37));
      objc_release(v37);
      if ( !v33 )
      {
        if ( byte_100804E10 == 1 )
        {
          v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v43 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v42,
            "log:format:",
            3,
            CFSTR("proxy stream <%@> socks5 relay does not support relay => %@:%hu"),
            v43,
            v13,
            v30);
          objc_release(v43);
          objc_release(v42);
        }
        v15 = v55;
        v14 = v56;
        v16 = v52;
        if ( (unsigned int)objc_msgSend(v55, "isTailscale") )
        {
          -[DLWProxyStream close](self, "close");
        }
        else
        {
          v44 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream udpSocket](self, "udpSocket"));
          -[GCDAsyncUdpSocket beginReceiving:](v44, "beginReceiving:", 0);
          objc_release(v44);
        }
        goto LABEL_30;
      }
      v38 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v53));
      -[DLWRelaySocket setSocketData:](v33, "setSocketData:", v38);
      objc_release(v38);
      v39 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream relaySockets](self, "relaySockets"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v39, "setObject:forKeyedSubscript:", v33, v31);
      objc_release(v39);
      v16 = v52;
      if ( v29 )
        v40 = v13;
      else
        v40 = v52;
      -[DLWRelaySocket connectToHost:port:](v33, "connectToHost:port:", v40, v30);
    }
    v14 = v56;
    -[DLWRelaySocket writePayload:host:port:](v33, "writePayload:host:port:", v56, v13, v30);
    v41 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream udpSocket](self, "udpSocket"));
    -[GCDAsyncUdpSocket beginReceiving:](v41, "beginReceiving:", 0);
    objc_release(v41);
    objc_release(v33);
    v15 = v55;
LABEL_30:
    objc_release(v31);
    goto LABEL_31;
  }
  if ( (unsigned int)objc_msgSend(v15, "isTailscale") )
  {
    v25 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel exitNodeRoutingServer](v25, "exitNodeRoutingServer"));
    objc_release(v25);
    v19 = v18 != 0;
    if ( v18 )
      goto LABEL_3;
  }
  v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "server"));
  if ( ((unsigned int)objc_msgSend(v15, "isVpn") & 1) != 0 )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_45;
    v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v54 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v28 = v11;
    if ( v26 )
      v51 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "type"));
    else
      v51 = CFSTR("None");
    v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "name"));
    v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "group"));
    v47 = (__CFString *)v46;
    v48 = CFSTR("PROXY");
    if ( v46 )
      v48 = v46;
    -[DLWLogger log:format:](
      v27,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> lookup host socks5 udp relay => %@:%hu server => %@ policy => %@ group => %@"),
      v54,
      v13,
      v28,
      v51,
      v45,
      v48);
    objc_release(v47);
    objc_release(v45);
    if ( v26 )
      objc_release(v51);
    objc_release(v54);
    v11 = v28;
  }
  else
  {
    v27 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWLogger direct](v27, "direct");
  }
  objc_release(v27);
LABEL_45:
  if ( !(unsigned int)objc_msgSend(v15, "isTailscale") )
  {
    v55 = v15;
    v56 = v14;
    v20 = 0;
    v29 = 1;
    goto LABEL_15;
  }
  if ( byte_100804E10 == 1 )
  {
    v49 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v50 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v49,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> tailscale socks5 udp relay unavailable => %@:%hu"),
      v50,
      v13,
      v11);
    objc_release(v50);
    objc_release(v49);
  }
  -[DLWProxyStream close](self, "close");
  v20 = 0;
LABEL_31:
  objc_release(v26);
  objc_release(v20);
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
}
