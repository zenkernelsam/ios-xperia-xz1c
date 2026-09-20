// -[DLWUdpTunnel handlePacket:] @ 0x1001b70e8 size=0x568
void __cdecl -[DLWUdpTunnel handlePacket:](DLWUdpTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w20
  char *v6; // x0
  char *v7; // x22
  __int128 *v8; // x1
  int v9; // w0
  DLWLogger *v10; // x20
  __int64 v11; // x23
  __int64 v12; // x24
  DLWRuleManager *v13; // x25
  NSString *v14; // x0
  NSString *v15; // x22
  NSMutableIndexSet *v16; // x25
  NSMutableIndexSet *v17; // x26
  unsigned __int8 v18; // w27
  DLWRuleManager *v19; // x25
  unsigned __int8 v20; // w26
  DLWDNSContext *v21; // x26
  id v22; // x25
  DLWLogger *v23; // x24
  DLWLogger *v24; // x24
  DLWLogger *v25; // x24
  __int64 v26; // [xsp+0h] [xbp-C0h]
  __int128 v27; // [xsp+20h] [xbp-A0h] BYREF
  char v28[46]; // [xsp+3Ah] [xbp-86h] BYREF

  v4 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v4, "isValidPacket") & 1) != 0 )
  {
    v5 = (unsigned int)objc_msgSend(v4, "isIPv6Packet");
    v6 = (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
    v7 = v6;
    if ( v5 )
    {
      v27 = *(_OWORD *)(v6 + 24);
      if ( !(_QWORD)v27 && (DWORD2(v27) == 0xFFFF || DWORD2(v27) == -65536) )
      {
        v8 = (__int128 *)((unsigned __int64)&v27 | 0xC);
        v9 = 2;
      }
      else
      {
        v8 = &v27;
        v9 = 30;
      }
      inet_ntop(v9, v8, v28, 0x2Eu);
      v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v28));
      v11 = bswap32(*((unsigned __int16 *)v7 + 21)) >> 16;
      v12 = bswap32(*((unsigned __int16 *)v7 + 20)) >> 16;
      if ( *((_WORD *)v7 + 22) != 7168 || *((_DWORD *)v7 + 13) != 1118048801 )
        goto LABEL_15;
      v13 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager stunResponseIpv6](v13, "stunResponseIpv6"));
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithUTF8String:](
                &OBJC_CLASS___NSString,
                "stringWithUTF8String:",
                inet_ntoa(*(in_addr *)(v6 + 16))));
      v11 = bswap32(*((unsigned __int16 *)v7 + 11)) >> 16;
      v12 = bswap32(*((unsigned __int16 *)v7 + 10)) >> 16;
      if ( *((_WORD *)v7 + 12) != 7168 || *((_DWORD *)v7 + 8) != 1118048801 )
      {
LABEL_15:
        v15 = 0;
        goto LABEL_16;
      }
      v13 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager stunResponseIp](v13, "stunResponseIp"));
    }
    v15 = v14;
    objc_release(v13);
    if ( -[NSString length](v15, "length") )
    {
      if ( byte_100804E10 == 1 )
      {
        v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v24,
          "log:format:",
          3,
          CFSTR("udp tunnel disallow stun host => %@ port => %hu fakeip => %@"),
          v10,
          v11,
          v15);
        objc_release(v24);
      }
      if ( (unsigned int)objc_msgSend(v4, "isIPv6Packet") )
        -[DLWUdpTunnel fakeStunPacket6:fakeIp:](self, "fakeStunPacket6:fakeIp:", v4, v15);
      else
        -[DLWUdpTunnel fakeStunPacket:fakeIp:](self, "fakeStunPacket:fakeIp:", v4, v15);
      goto LABEL_29;
    }
    if ( -[DLWUdpTunnel disableSTUN](self, "disableSTUN") )
    {
      if ( byte_100804E10 != 1 )
        goto LABEL_28;
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v23,
        "log:format:",
        3,
        CFSTR("udp tunnel disallow stun host => %@ port => %hu"),
        v10,
        v11);
      goto LABEL_27;
    }
LABEL_16:
    v16 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel allowPorts](self, "allowPorts"));
    if ( -[NSMutableIndexSet count](v16, "count") )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel allowPorts](self, "allowPorts"));
      v18 = (unsigned __int8)-[NSMutableIndexSet containsIndex:](v17, "containsIndex:", (unsigned int)v11);
      objc_release(v17);
      objc_release(v16);
      if ( (v18 & 1) == 0 )
      {
LABEL_25:
        if ( byte_100804E10 != 1 )
        {
LABEL_28:
          -[DLWUdpTunnel rejectPacket:type:](self, "rejectPacket:type:", v4, 0);
LABEL_29:
          objc_release(v15);
          goto LABEL_30;
        }
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v23, "log:format:", 0, CFSTR("udp tunnel disallow host => %@ port => %hu"), v10, v11);
LABEL_27:
        objc_release(v23);
        goto LABEL_28;
      }
    }
    else
    {
      objc_release(v16);
    }
    v19 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v20 = -[DLWRuleManager allowUdpPort:](v19, "allowUdpPort:", v11);
    objc_release(v19);
    if ( (v20 & 1) != 0 )
    {
      if ( ((unsigned int)-[DLWLogger isFakeIp](v10, "isFakeIp") & 1) != 0 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
        v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext domainOfAddress:](v21, "domainOfAddress:", v10));
        objc_release(v21);
        if ( v22 )
        {
          if ( -[DLWUdpTunnel relayEnabled](self, "relayEnabled") )
            -[DLWUdpTunnel prepareRelayPacket:host:port:sport:isDomain:](
              self,
              "prepareRelayPacket:host:port:sport:isDomain:",
              v4,
              v22,
              v11,
              v12,
              1);
          else
            -[DLWUdpTunnel sendPacket:domain:port:sport:options:](
              self,
              "sendPacket:domain:port:sport:options:",
              v4,
              v22,
              v11,
              v12,
              36);
        }
        else
        {
          if ( byte_100804E10 == 1 )
          {
            v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](v25, "log:format:", 0, CFSTR("udp tunnel invalid dummy ip => %@:%hu"), v10, v11);
            objc_release(v25);
          }
          -[DLWUdpTunnel rejectPacket:type:](self, "rejectPacket:type:", v4, 0);
        }
        objc_release(v22);
      }
      else if ( -[DLWUdpTunnel relayEnabled](self, "relayEnabled") )
      {
        -[DLWUdpTunnel prepareRelayPacket:host:port:sport:isDomain:](
          self,
          "prepareRelayPacket:host:port:sport:isDomain:",
          v4,
          v10,
          v11,
          v12,
          0);
      }
      else
      {
        LOBYTE(v26) = 0;
        -[DLWUdpTunnel sendPacket:host:ip:port:sport:server:quicMatched:](
          self,
          "sendPacket:host:ip:port:sport:server:quicMatched:",
          v4,
          v10,
          0,
          v11,
          v12,
          0,
          v26);
      }
      goto LABEL_29;
    }
    goto LABEL_25;
  }
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v10, "log:format:", 0, CFSTR("udp tunnel error packet"));
LABEL_30:
    objc_release(v10);
  }
  objc_release(v4);
}