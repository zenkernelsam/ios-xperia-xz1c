// -[DLWPacketTunnelProvider translateAndWritePackets:withProtocols:] @ 0x100104c94 size=0x6fc
void __cdecl -[DLWPacketTunnelProvider translateAndWritePackets:withProtocols:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x20
  id v7; // x24
  unsigned __int64 v8; // x22
  void *v9; // x25
  void *v10; // x23
  unsigned __int8 v11; // w27
  void *v12; // x26
  char *v13; // x0
  char *v14; // x28
  unsigned int *v15; // x23
  DLWTailscaleTunnel *v16; // x21
  unsigned int v17; // w23
  int v18; // w8
  int v19; // w21
  __int64 v20; // x0
  DLWRuleManager *v21; // x21
  unsigned int v22; // w23
  DLWTailscaleTunnel *v23; // x24
  unsigned int v24; // w21
  DLWTailscaleTunnel *v25; // x0
  __objc2_class *v26; // x0
  int v27; // w8
  unsigned int v28; // w21
  DLWUdpTunnel *v29; // x21
  __int64 v30; // x0
  DLWLogger *v31; // x21
  void *v32; // x21
  NSArray *v33; // x23
  NSNumber *v34; // x24
  NSNumber **v35; // x2
  int v36; // w8
  unsigned int v37; // w27
  unsigned int v38; // w21
  DLWRuleManager *v39; // x24
  unsigned int v40; // w21
  DLWRuleManager *v41; // x0
  DLWLogger *v42; // x21
  NSArray *v43; // x27
  unsigned int v44; // w21
  unsigned int v45; // w21
  DLWRuleManager *v46; // x21
  unsigned int v47; // w23
  id v48; // [xsp+8h] [xbp-A8h]
  __int128 v49; // [xsp+10h] [xbp-A0h] BYREF
  NSNumber *v50; // [xsp+28h] [xbp-88h] BYREF
  void *v51; // [xsp+30h] [xbp-80h] BYREF
  NSNumber *v52; // [xsp+38h] [xbp-78h] BYREF
  void *v53; // [xsp+40h] [xbp-70h] BYREF
  char v54[8]; // [xsp+48h] [xbp-68h] BYREF
  char v55[8]; // [xsp+50h] [xbp-60h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( objc_msgSend(v6, "count") )
  {
    v8 = 0;
    v48 = v7;
    do
    {
      v9 = objc_autoreleasePoolPush();
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "objectAtIndexedSubscript:", v8));
      v11 = (unsigned __int8)objc_msgSend(v10, "unsignedIntValue");
      objc_release(v10);
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectAtIndexedSubscript:", v8));
      v13 = (char *)objc_msgSend(objc_retainAutorelease(v12), "bytes");
      v14 = v13;
      if ( v11 == 2 )
      {
        v15 = (unsigned int *)(v13 + 16);
        if ( *((_DWORD *)v13 + 3) == *((_DWORD *)v13 + 4) )
        {
          sub_1005218B0(self, v12, v55, v54);
          goto LABEL_65;
        }
        if ( -[DLWPacketTunnelProvider sideStoreCompatibility](self, "sideStoreCompatibility") && *v15 == 16779018 )
        {
          -[DLWPacketTunnelProvider handleSideStorePacket:](self, "handleSideStorePacket:", v12);
        }
        else
        {
          if ( -[DLWPacketTunnelProvider tailscaleEnabled](self, "tailscaleEnabled") )
          {
            v23 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
            v24 = -[DLWTailscaleTunnel shouldRouteIPv4Address:](v23, "shouldRouteIPv4Address:", v14 + 16);
            v25 = v23;
            v7 = v48;
            objc_release(v25);
            if ( v24 )
              goto LABEL_22;
          }
          v27 = (unsigned __int8)v14[9];
          switch ( v27 )
          {
            case 1:
              if ( *((_BYTE *)objc_msgSend(objc_retainAutorelease(v12), "bytes") + 20) != 3 )
              {
LABEL_46:
                v26 = &OBJC_CLASS___DLWIcmpTunnel;
LABEL_63:
                v29 = objc_retainAutoreleasedReturnValue(-[__objc2_class sharedInstance](v26, "sharedInstance"));
                -[DLWUdpTunnel inputPacket:](v29, "inputPacket:", v12);
                goto LABEL_64;
              }
LABEL_29:
              v29 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
              -[DLWUdpTunnel icmpPacket:](v29, "icmpPacket:", v12);
LABEL_64:
              objc_release(v29);
              break;
            case 17:
              v37 = *((unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v12), "bytes") + 11);
              if ( v37 == 13568 && (v38 = *v15, v38 == *(_DWORD *)(sub_100045F34() + 12))
                || (v39 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance")),
                    v40 = -[DLWRuleManager hijackDNSWithAddress:port:](
                            v39,
                            "hijackDNSWithAddress:port:",
                            *v15,
                            __rev16(v37)),
                    v41 = v39,
                    v7 = v48,
                    objc_release(v41),
                    v40) )
              {
                v26 = &OBJC_CLASS___DLWDNSTunnel;
                goto LABEL_63;
              }
              if ( v37 == 20480 )
              {
                v44 = *v15;
                if ( v44 == *(_DWORD *)(sub_100045F34() + 16) )
                {
                  v29 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider controlDispatcher](self, "controlDispatcher"));
                  -[DLWUdpTunnel handlePacket:](v29, "handlePacket:", v12);
                  goto LABEL_64;
                }
              }
              v45 = *v15;
              if ( v45 != *(_DWORD *)(sub_100045F34() + 20) )
              {
                if ( v37 != 47873 )
                  goto LABEL_62;
                v46 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
                v47 = -[DLWRuleManager isBlockAllQUIC](v46, "isBlockAllQUIC");
                objc_release(v46);
                if ( !v47 )
                  goto LABEL_62;
              }
              -[DLWPacketTunnelProvider rejectPacket4:type:](self, "rejectPacket4:type:", v12, 0);
              break;
            case 6:
              v28 = *v15;
              if ( v28 != *(_DWORD *)(sub_100045F34() + 20) )
              {
                v36 = *(unsigned __int8 *)v15;
                goto LABEL_52;
              }
              -[DLWPacketTunnelProvider rejectTCPPacket4:](self, "rejectTCPPacket4:", v12);
              break;
            default:
              if ( byte_100804E10 == 1 )
              {
                v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                -[DLWLogger log:format:](
                  v42,
                  "log:format:",
                  3,
                  CFSTR("tunnel provider drop ipv4 packet => %d"),
                  (unsigned __int8)v14[9]);
                objc_release(v42);
              }
              v32 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
              v53 = v12;
              v33 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v53, 1));
              v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v11));
              v52 = v34;
              v35 = &v52;
LABEL_50:
              v43 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v35, 1));
              objc_msgSend(v32, "writePackets:withProtocols:", v33, v43);
              objc_release(v43);
              objc_release(v34);
              objc_release(v33);
              objc_release(v32);
              v7 = v48;
              break;
          }
        }
      }
      else
      {
        v49 = *(_OWORD *)(v13 + 24);
        if ( -[DLWPacketTunnelProvider tailscaleEnabled](self, "tailscaleEnabled") )
        {
          v16 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
          v17 = -[DLWTailscaleTunnel shouldRouteIPv6Address:](v16, "shouldRouteIPv6Address:", &v49);
          objc_release(v16);
          if ( v17 )
          {
LABEL_22:
            v26 = &OBJC_CLASS___DLWTailscaleTunnel;
            goto LABEL_63;
          }
        }
        v18 = (unsigned __int8)v14[6];
        switch ( v18 )
        {
          case 6:
            v30 = sub_100045F34();
            if ( (_QWORD)v49 || DWORD2(v49) != 0xFFFF && DWORD2(v49) != -65536 || HIDWORD(v49) != *(_DWORD *)(v30 + 20) )
            {
              if ( (_QWORD)v49 == 0x6F72776F64616853LL && DWORD2(v49) == 1952803683 )
              {
                v36 = BYTE12(v49);
LABEL_52:
                if ( v36 == 240 )
                {
                  v26 = &OBJC_CLASS___DLWLwipRouteManager;
                  goto LABEL_63;
                }
              }
              v26 = &OBJC_CLASS___DLWTcpTunnel;
              goto LABEL_63;
            }
            -[DLWPacketTunnelProvider rejectTCPPacket6:](self, "rejectTCPPacket6:", v12);
            break;
          case 58:
            if ( *((_BYTE *)objc_msgSend(objc_retainAutorelease(v12), "bytes") + 40) != 1 )
              goto LABEL_46;
            goto LABEL_29;
          case 17:
            v19 = *((unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v12), "bytes") + 21);
            v20 = sub_100045F34();
            if ( (_QWORD)v49 || DWORD2(v49) != 0xFFFF && DWORD2(v49) != -65536 || HIDWORD(v49) != *(_DWORD *)(v20 + 20) )
            {
              if ( v19 != 47873
                || (v21 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance")),
                    v22 = -[DLWRuleManager isBlockAllQUIC](v21, "isBlockAllQUIC"),
                    objc_release(v21),
                    !v22) )
              {
LABEL_62:
                v26 = &OBJC_CLASS___DLWUdpTunnel;
                goto LABEL_63;
              }
            }
            -[DLWPacketTunnelProvider rejectPacket6:type:](self, "rejectPacket6:type:", v12, 0);
            break;
          default:
            if ( byte_100804E10 == 1 )
            {
              v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v31,
                "log:format:",
                3,
                CFSTR("tunnel provider drop ipv6 packet => %d"),
                (unsigned __int8)v14[6]);
              objc_release(v31);
            }
            v32 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
            v51 = v12;
            v33 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v51, 1));
            v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v11));
            v50 = v34;
            v35 = &v50;
            goto LABEL_50;
        }
      }
LABEL_65:
      objc_release(v12);
      objc_autoreleasePoolPop(v9);
      ++v8;
    }
    while ( v8 < (unsigned __int64)objc_msgSend(v6, "count") );
  }
  objc_release(v7);
  objc_release(v6);
}