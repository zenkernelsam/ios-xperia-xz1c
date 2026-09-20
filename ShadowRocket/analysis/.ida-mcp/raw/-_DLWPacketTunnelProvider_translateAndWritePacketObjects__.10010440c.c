// -[DLWPacketTunnelProvider translateAndWritePacketObjects:] @ 0x10010440c size=0x888
void __cdecl -[DLWPacketTunnelProvider translateAndWritePacketObjects:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x0
  unsigned __int64 v6; // x21
  __int64 v7; // x23
  __int64 v8; // x8
  void *v9; // x25
  void *v10; // x24
  unsigned int v11; // w26
  void *v12; // x28
  char *v13; // x27
  unsigned int *v14; // x26
  DLWUdpTunnel *v15; // x25
  DLWUdpTunnel *v16; // x0
  DLWTailscaleTunnel *v17; // x22
  unsigned int v18; // w26
  __objc2_class *v19; // x0
  int v20; // w8
  void *v21; // x22
  unsigned __int16 *v22; // x26
  int v23; // w22
  __int64 v24; // x0
  DLWRuleManager *v25; // x22
  unsigned int v26; // w26
  DLWUdpTunnel *v27; // x26
  DLWTailscaleTunnel *v28; // x28
  unsigned int v29; // w22
  __objc2_class *v30; // x0
  int v31; // w8
  unsigned int v32; // w22
  DLWUdpTunnel *v33; // x22
  void *v34; // x22
  _BYTE *v35; // x26
  NSArray *v36; // x22
  __int64 v37; // x0
  DLWLogger *v38; // x22
  void *v39; // x22
  unsigned __int16 *v40; // x27
  unsigned int v41; // w28
  unsigned int v42; // w22
  DLWRuleManager *v43; // x27
  unsigned int v44; // w22
  void *v45; // x22
  _BYTE *v46; // x26
  NSArray *v47; // x25
  DLWLogger *v48; // x22
  unsigned int v49; // w22
  unsigned int v50; // w22
  DLWRuleManager *v51; // x22
  unsigned int v52; // w26
  void *v53; // x0
  __int64 v54; // [xsp+18h] [xbp-158h]
  __int128 v55; // [xsp+20h] [xbp-150h] BYREF
  __int128 v56; // [xsp+30h] [xbp-140h] BYREF
  __int128 v57; // [xsp+40h] [xbp-130h]
  __int128 v58; // [xsp+50h] [xbp-120h]
  __int128 v59; // [xsp+60h] [xbp-110h]
  void *v60; // [xsp+78h] [xbp-F8h] BYREF
  void *v61; // [xsp+80h] [xbp-F0h] BYREF
  char v62[8]; // [xsp+88h] [xbp-E8h] BYREF
  _BYTE v63[128]; // [xsp+90h] [xbp-E0h] BYREF

  v56 = 0u;
  v57 = 0u;
  v58 = 0u;
  v59 = 0u;
  v4 = objc_retain(objc_retain(a3));
  v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v56, v63, 16);
  if ( v5 )
  {
    v6 = (unsigned __int64)v5;
    v7 = 0;
    v8 = *(_QWORD *)v57;
    v54 = *(_QWORD *)v57;
    while ( 1 )
    {
      if ( v8 != v54 )
        objc_enumerationMutation(v4);
      v9 = *(void **)(*((_QWORD *)&v56 + 1) + 8 * v7);
      v10 = objc_autoreleasePoolPush();
      v11 = (unsigned int)objc_msgSend(v9, "protocolFamily");
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
      v13 = (char *)objc_msgSend(objc_retainAutorelease(v12), "bytes");
      objc_release(v12);
      if ( v11 != 2 )
        break;
      v14 = (unsigned int *)(v13 + 16);
      if ( *((_DWORD *)v13 + 3) != *((_DWORD *)v13 + 4) )
      {
        if ( -[DLWPacketTunnelProvider sideStoreCompatibility](self, "sideStoreCompatibility") && *v14 == 16779018 )
        {
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
          -[DLWPacketTunnelProvider handleSideStorePacket:](self, "handleSideStorePacket:", v15);
          v16 = v15;
LABEL_75:
          objc_release(v16);
          goto LABEL_76;
        }
        if ( -[DLWPacketTunnelProvider tailscaleEnabled](self, "tailscaleEnabled") )
        {
          v28 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
          v29 = -[DLWTailscaleTunnel shouldRouteIPv4Address:](v28, "shouldRouteIPv4Address:", v13 + 16);
          objc_release(v28);
          if ( v29 )
          {
            v30 = &OBJC_CLASS___DLWTailscaleTunnel;
            goto LABEL_72;
          }
        }
        v31 = (unsigned __int8)v13[9];
        switch ( v31 )
        {
          case 1:
            v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
            v46 = objc_msgSend(objc_retainAutorelease(v45), "bytes");
            objc_release(v45);
            if ( v46[20] != 3 )
            {
              v30 = &OBJC_CLASS___DLWIcmpTunnel;
              goto LABEL_72;
            }
            v33 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
            v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
            -[DLWUdpTunnel icmpPacket:](v33, "icmpPacket:", v47);
            break;
          case 17:
            v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
            v40 = (unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v39), "bytes");
            objc_release(v39);
            v41 = v40[11];
            if ( v41 == 13568 && (v42 = *v14, v42 == *(_DWORD *)(sub_100045F34() + 12))
              || (v43 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance")),
                  v44 = -[DLWRuleManager hijackDNSWithAddress:port:](
                          v43,
                          "hijackDNSWithAddress:port:",
                          *v14,
                          __rev16(v41)),
                  objc_release(v43),
                  v44) )
            {
              v30 = &OBJC_CLASS___DLWDNSTunnel;
              goto LABEL_72;
            }
            if ( v41 == 20480 && (v49 = *v14, v49 == *(_DWORD *)(sub_100045F34() + 16)) )
            {
              v33 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider controlDispatcher](self, "controlDispatcher"));
              v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
              -[DLWUdpTunnel handlePacket:](v33, "handlePacket:", v47);
            }
            else
            {
              v50 = *v14;
              if ( v50 == *(_DWORD *)(sub_100045F34() + 20)
                || v41 == 47873
                && (v51 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance")),
                    v52 = -[DLWRuleManager isBlockAllQUIC](v51, "isBlockAllQUIC"),
                    objc_release(v51),
                    v52) )
              {
                v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
                -[DLWPacketTunnelProvider rejectPacket4:type:](self, "rejectPacket4:type:", v33, 0);
                goto LABEL_74;
              }
              v30 = &OBJC_CLASS___DLWUdpTunnel;
LABEL_72:
              v33 = objc_retainAutoreleasedReturnValue(-[__objc2_class sharedInstance](v30, "sharedInstance"));
              v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
              -[DLWUdpTunnel inputPacket:](v33, "inputPacket:", v47);
            }
            break;
          case 6:
            v32 = *v14;
            if ( v32 == *(_DWORD *)(sub_100045F34() + 20) )
            {
              v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
              -[DLWPacketTunnelProvider rejectTCPPacket4:](self, "rejectTCPPacket4:", v33);
LABEL_74:
              v16 = v33;
              goto LABEL_75;
            }
            if ( *(unsigned __int8 *)v14 == 240 )
              v30 = &OBJC_CLASS___DLWLwipRouteManager;
            else
              v30 = &OBJC_CLASS___DLWTcpTunnel;
            goto LABEL_72;
          default:
            if ( byte_100804E10 == 1 )
            {
              v48 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v48,
                "log:format:",
                3,
                CFSTR("tunnel provider drop ipv4 packet => %d, %s"),
                (unsigned __int8)v13[9],
                inet_ntoa(*(in_addr *)(v13 + 16)));
              objc_release(v48);
            }
            v33 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
            v61 = v9;
            v47 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v61, 1));
            -[DLWUdpTunnel writePacketObjects:](v33, "writePacketObjects:", v47);
            break;
        }
        objc_release(v47);
        goto LABEL_74;
      }
      sub_100521838(self, v9, v62);
LABEL_76:
      objc_autoreleasePoolPop(v10);
      if ( ++v7 >= v6 )
      {
        v53 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v56, v63, 16);
        if ( !v53 )
          goto LABEL_81;
        v6 = (unsigned __int64)v53;
        v7 = 0;
      }
      v8 = *(_QWORD *)v57;
    }
    v55 = *(_OWORD *)(v13 + 24);
    if ( -[DLWPacketTunnelProvider tailscaleEnabled](self, "tailscaleEnabled") )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
      v18 = -[DLWTailscaleTunnel shouldRouteIPv6Address:](v17, "shouldRouteIPv6Address:", &v55);
      objc_release(v17);
      if ( v18 )
      {
        v19 = &OBJC_CLASS___DLWTailscaleTunnel;
        goto LABEL_57;
      }
    }
    v20 = (unsigned __int8)v13[6];
    switch ( v20 )
    {
      case 6:
        v37 = sub_100045F34();
        if ( (_QWORD)v55 || DWORD2(v55) != 0xFFFF && DWORD2(v55) != -65536 || HIDWORD(v55) != *(_DWORD *)(v37 + 20) )
        {
          if ( (_QWORD)v55 == 0x6F72776F64616853LL && DWORD2(v55) == 1952803683 && BYTE12(v55) == 240 )
            v19 = &OBJC_CLASS___DLWLwipRouteManager;
          else
            v19 = &OBJC_CLASS___DLWTcpTunnel;
          goto LABEL_57;
        }
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
        -[DLWPacketTunnelProvider rejectTCPPacket6:](self, "rejectTCPPacket6:", v27);
        break;
      case 58:
        v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
        v35 = objc_msgSend(objc_retainAutorelease(v34), "bytes");
        objc_release(v34);
        if ( v35[40] == 1 )
        {
          v27 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
          v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
          -[DLWUdpTunnel icmpPacket:](v27, "icmpPacket:", v36);
LABEL_58:
          objc_release(v36);
          break;
        }
        v19 = &OBJC_CLASS___DLWIcmpTunnel;
LABEL_57:
        v27 = objc_retainAutoreleasedReturnValue(-[__objc2_class sharedInstance](v19, "sharedInstance"));
        v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
        -[DLWUdpTunnel inputPacket:](v27, "inputPacket:", v36);
        goto LABEL_58;
      case 17:
        v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
        v22 = (unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v21), "bytes");
        objc_release(v21);
        v23 = v22[21];
        v24 = sub_100045F34();
        if ( (_QWORD)v55 || DWORD2(v55) != 0xFFFF && DWORD2(v55) != -65536 || HIDWORD(v55) != *(_DWORD *)(v24 + 20) )
        {
          if ( v23 != 47873
            || (v25 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance")),
                v26 = -[DLWRuleManager isBlockAllQUIC](v25, "isBlockAllQUIC"),
                objc_release(v25),
                !v26) )
          {
            v19 = &OBJC_CLASS___DLWUdpTunnel;
            goto LABEL_57;
          }
        }
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "data"));
        -[DLWPacketTunnelProvider rejectPacket6:type:](self, "rejectPacket6:type:", v27, 0);
        break;
      default:
        if ( byte_100804E10 == 1 )
        {
          v38 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v38,
            "log:format:",
            3,
            CFSTR("tunnel provider drop ipv6 packet => %d"),
            (unsigned __int8)v13[6]);
          objc_release(v38);
        }
        v27 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
        v60 = v9;
        v36 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v60, 1));
        -[DLWUdpTunnel writePacketObjects:](v27, "writePacketObjects:", v36);
        goto LABEL_58;
    }
    v16 = v27;
    goto LABEL_75;
  }
LABEL_81:
  objc_release(v4);
  objc_release(v4);
}