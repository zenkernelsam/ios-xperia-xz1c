// -[DLWUdpTunnel forwardPacket:withRuleMeta:] @ 0x1001b7f70 size=0x86c
void __cdecl -[DLWUdpTunnel forwardPacket:withRuleMeta:](DLWUdpTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x21
  unsigned __int8 v9; // w26
  void *v10; // x25
  void *v11; // x24
  void *v12; // x22
  void *v13; // x27
  void *v14; // x28
  const __CFString *v15; // x5
  void *v16; // x27
  void *v17; // x27
  unsigned int v18; // w28
  DLWLogger *v19; // x27
  void *v20; // x28
  void *v21; // x26
  void *v22; // x24
  id v23; // x25
  void *v24; // x24
  unsigned int v25; // w25
  void *v26; // x26
  void *v27; // x24
  void *v28; // x27
  void *v29; // x28
  void *v30; // x25
  DLWLogger *v31; // x24
  void *v32; // x0
  void *v33; // x0
  void *v34; // x27
  NSString *v35; // x27
  void *v36; // x28
  void *v37; // x22
  DLWRuleManager *v38; // x24
  const __CFString *v39; // x5
  void *v40; // x27
  void *v41; // x24
  DLWLogger *v42; // x24
  void *v43; // x26
  id v44; // x25
  void *v45; // x0
  NSString *v46; // x24
  NSString *v47; // x0
  void *v48; // x27
  DLWLogger *v49; // x24
  void *v50; // x26
  id v51; // x25
  void *v52; // x0
  DLWLogger *v53; // x0
  DLWLogger *v54; // x24
  void *v55; // x26
  id v56; // x25
  void *v57; // x0
  __int64 v58; // [xsp+0h] [xbp-A0h]
  id v59; // [xsp+20h] [xbp-80h]
  id v60; // [xsp+28h] [xbp-78h]
  DLWLogger *v61; // [xsp+30h] [xbp-70h]
  id v62; // [xsp+38h] [xbp-68h]
  id v63; // [xsp+38h] [xbp-68h]
  void *v64; // [xsp+40h] [xbp-60h]
  void *v65; // [xsp+40h] [xbp-60h]
  id v66; // [xsp+48h] [xbp-58h]
  id v67; // [xsp+48h] [xbp-58h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
  v9 = (unsigned __int8)objc_msgSend(v7, "isDomain");
  v10 = objc_msgSend(v7, "port");
  v11 = objc_msgSend(v7, "sport");
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "finalResult"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "domain"));
  if ( v13 )
  {
    objc_msgSend(v12, "maybeVpnWithHost:", v13);
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
    objc_msgSend(v12, "maybeVpnWithHost:", v14);
    objc_release(v14);
  }
  objc_release(v13);
  if ( (unsigned int)objc_msgSend(v12, "isUdpRejectWithQUIC:", objc_msgSend(v7, "quicMatched")) )
  {
    if ( (unsigned int)objc_msgSend(v7, "quicMatched") && ((unsigned int)objc_msgSend(v12, "isReject") & 1) == 0 )
      objc_msgSend(v12, "setFlags:", (unsigned int)objc_msgSend(v12, "flags") | 0x400);
    v15 = CFSTR("rule reject");
    goto LABEL_9;
  }
  if ( (unsigned int)objc_msgSend(v12, "isDirect") )
  {
    if ( (unsigned int)objc_msgSend(v12, "isResolved") )
    {
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "destIP"));
      objc_release(v16);
      if ( !v16 )
      {
        v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "ruleManager"));
        if ( ((unsigned int)-[NSString dnsDirectFallbackProxy](v35, "dnsDirectFallbackProxy") & 1) == 0 )
        {
          v39 = CFSTR("dns resolve failed");
          goto LABEL_47;
        }
        v36 = objc_retainAutoreleasedReturnValue(-[NSString ruleOfFinal](v35, "ruleOfFinal"));
        objc_release(v12);
        v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "domain"));
        if ( v37 )
        {
          objc_msgSend(v36, "maybeVpnWithHost:", v37);
        }
        else
        {
          v67 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
          objc_msgSend(v36, "maybeVpnWithHost:", v67);
          objc_release(v67);
        }
        objc_release(v37);
        if ( ((unsigned int)objc_msgSend(v36, "isVpn") & 1) == 0 )
        {
          -[DLWUdpTunnel rejectRelayPacket:meta:result:reason:](
            self,
            "rejectRelayPacket:meta:result:reason:",
            v6,
            v7,
            v36,
            CFSTR("fallback final not proxy"));
          v12 = v36;
          goto LABEL_48;
        }
        objc_release(v35);
        v12 = v36;
      }
    }
  }
  if ( (unsigned int)objc_msgSend(v12, "isVpn") )
  {
    v66 = v11;
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
    v18 = (unsigned int)objc_msgSend(v17, "supportsFinalRelay");
    objc_release(v17);
    if ( v18 )
    {
      v64 = v10;
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v62 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v62, "host"));
        v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
        v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "port"));
        v23 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
        -[DLWLogger log:format:](
          v19,
          "log:format:",
          3,
          CFSTR("udp tunnel send packet to relay server %@:%@ from %@:%hu"),
          v20,
          v22,
          v23,
          v66);
        objc_release(v23);
        objc_release(v22);
        objc_release(v21);
        objc_release(v20);
        objc_release(v62);
        objc_release(v19);
      }
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
      v25 = (unsigned int)objc_msgSend(v24, "supportsL3");
      objc_release(v24);
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
      if ( v25 )
      {
        -[DLWUdpTunnel sendL3Packet:server:meta:](self, "sendL3Packet:server:meta:", v6, v26, v7);
      }
      else
      {
        LOBYTE(v58) = (unsigned __int8)objc_msgSend(v7, "quicMatched");
        -[DLWUdpTunnel sendPacket:host:ip:port:sport:server:quicMatched:](
          self,
          "sendPacket:host:ip:port:sport:server:quicMatched:",
          v6,
          v8,
          0,
          v64,
          v66,
          v26,
          v58);
      }
      objc_release(v26);
      -[DLWUdpTunnel logRelayResultWithMeta:result:](self, "logRelayResultWithMeta:result:", v7, v12);
      goto LABEL_50;
    }
    v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
    objc_release(v27);
    if ( v27 )
    {
      if ( byte_100804E10 )
      {
        v61 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v63 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
        v59 = objc_retainAutoreleasedReturnValue(objc_msgSend(v63, "type"));
        v60 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
        v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v60, "host"));
        v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "server"));
        v65 = v10;
        v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "port"));
        v31 = v61;
        -[DLWLogger log:format:](
          v61,
          "log:format:",
          3,
          CFSTR("udp tunnel relay server %@ => %@:%@ does not support relay"),
          v59,
          v28,
          v30);
        v32 = v30;
        v10 = v65;
        objc_release(v32);
        objc_release(v29);
        v33 = v28;
        v34 = v63;
        objc_release(v33);
        objc_release(v60);
        objc_release(v59);
LABEL_29:
        objc_release(v34);
        objc_release(v31);
      }
    }
    else if ( byte_100804E10 )
    {
      v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "name"));
      -[DLWLogger log:format:](v31, "log:format:", 3, CFSTR("udp tunnel relay server %@ is not exists"), v34);
      goto LABEL_29;
    }
    v38 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v35 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager udpPolicyNotSupportedBehaviour](v38, "udpPolicyNotSupportedBehaviour"));
    objc_release(v38);
    if ( -[NSString isEqualToString:](v35, "isEqualToString:", CFSTR("REJECT")) )
    {
      v39 = CFSTR("udp relay unsupported");
LABEL_47:
      -[DLWUdpTunnel rejectRelayPacket:meta:result:reason:](
        self,
        "rejectRelayPacket:meta:result:reason:",
        v6,
        v7,
        v12,
        v39);
LABEL_48:
      v47 = v35;
LABEL_49:
      objc_release(v47);
      goto LABEL_50;
    }
    objc_release(v35);
    v11 = v66;
  }
  if ( (v9 & 1) != 0 )
  {
    v40 = v11;
    v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "destIP"));
    objc_release(v41);
    if ( v41 )
    {
      if ( byte_100804E10 == 1 )
      {
        v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v43 = v10;
        v44 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
        -[DLWLogger log:format:](
          v42,
          "log:format:",
          3,
          CFSTR("udp tunnel send packet to server %@:%hu from %@:%hu"),
          v8,
          v43,
          v44,
          v40);
        v45 = v44;
        v10 = v43;
        objc_release(v45);
        objc_release(v42);
      }
      -[DLWUdpTunnel logRelayResultWithMeta:result:](self, "logRelayResultWithMeta:result:", v7, v12);
      v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "destIP"));
      LOBYTE(v58) = 0;
      -[DLWUdpTunnel sendPacket:host:ip:port:sport:server:quicMatched:](
        self,
        "sendPacket:host:ip:port:sport:server:quicMatched:",
        v6,
        v8,
        v46,
        v10,
        v40,
        0,
        v58);
      v47 = v46;
      goto LABEL_49;
    }
    if ( (unsigned int)objc_msgSend(v12, "isResolved") )
    {
      v15 = CFSTR("dns resolve failed");
LABEL_9:
      -[DLWUdpTunnel rejectRelayPacket:meta:result:reason:](
        self,
        "rejectRelayPacket:meta:result:reason:",
        v6,
        v7,
        v12,
        v15);
      goto LABEL_50;
    }
    if ( byte_100804E10 == 1 )
    {
      v54 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v55 = v10;
      v56 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
      -[DLWLogger log:format:](
        v54,
        "log:format:",
        3,
        CFSTR("udp tunnel send packet to server %@:%hu from %@:%hu"),
        v8,
        v55,
        v56,
        v40);
      v57 = v56;
      v10 = v55;
      objc_release(v57);
      objc_release(v54);
    }
    -[DLWUdpTunnel logRelayResultWithMeta:result:](self, "logRelayResultWithMeta:result:", v7, v12);
    -[DLWUdpTunnel sendPacket:domain:port:sport:](self, "sendPacket:domain:port:sport:", v6, v8, v10, v40);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v48 = v11;
      v49 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v50 = v10;
      v51 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
      -[DLWLogger log:format:](
        v49,
        "log:format:",
        3,
        CFSTR("udp tunnel send packet to server %@:%hu from %@:%hu"),
        v8,
        v50,
        v51,
        v48);
      v52 = v51;
      v10 = v50;
      objc_release(v52);
      v53 = v49;
      v11 = v48;
      objc_release(v53);
    }
    -[DLWUdpTunnel logRelayResultWithMeta:result:](self, "logRelayResultWithMeta:result:", v7, v12);
    LOBYTE(v58) = 0;
    -[DLWUdpTunnel sendPacket:host:ip:port:sport:server:quicMatched:](
      self,
      "sendPacket:host:ip:port:sport:server:quicMatched:",
      v6,
      v8,
      0,
      v10,
      v11,
      0,
      v58);
  }
LABEL_50:
  objc_release(v12);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}