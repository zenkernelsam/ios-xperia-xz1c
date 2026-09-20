// -[DLWTcpRelaySocket sendPendingPackets] @ 0x1000b4ac8
void __cdecl -[DLWTcpRelaySocket sendPendingPackets](DLWTcpRelaySocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  NSMutableArray *v5; // x22
  NSMutableArray *v6; // x21
  void *v7; // x0
  void *v8; // x22
  __int64 v9; // x20
  __int64 v10; // x26
  void *v11; // x27
  id v12; // x23
  DLWUdpSocket *v13; // x24
  DLWUdpSocket *v14; // x24
  DLWRelaySocket *v15; // x24
  NSString *v16; // x25
  void *v17; // x0
  NSMutableArray *v18; // x21
  DLWRelaySocket *v19; // x21
  DLWUdpSocket *v20; // x0
  DLWChainSocket *v21; // x19
  unsigned __int8 v22; // w21
  __int128 v23; // [xsp+10h] [xbp-120h] BYREF
  __int128 v24; // [xsp+20h] [xbp-110h]
  __int128 v25; // [xsp+30h] [xbp-100h]
  __int128 v26; // [xsp+40h] [xbp-F0h]
  _BYTE v27[128]; // [xsp+58h] [xbp-D8h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket packets](self, "packets"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      3,
      CFSTR("relay socket <%@> send pending packets => %ld"),
      v4,
      -[NSMutableArray count](v5, "count"));
    objc_release(v5);
    objc_release(v4);
    objc_release(v3);
  }
  v25 = 0u;
  v26 = 0u;
  v23 = 0u;
  v24 = 0u;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket packets](self, "packets"));
  v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v6,
         "countByEnumeratingWithState:objects:count:",
         &v23,
         v27,
         16);
  if ( !v7 )
  {
    v9 = 0;
    goto LABEL_20;
  }
  v8 = v7;
  v9 = 0;
  v10 = *(_QWORD *)v24;
  do
  {
    v11 = 0;
    do
    {
      if ( *(_QWORD *)v24 != v10 )
        objc_enumerationMutation(v6);
      v12 = objc_retainAutoreleasedReturnValue(
              -[DLWTcpRelaySocket udpTransportWriteData:](
                self,
                "udpTransportWriteData:",
                *(_QWORD *)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)v11)));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
      objc_release(v13);
      if ( v13 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
        -[DLWUdpSocket writeData:](v14, "writeData:", v12);
LABEL_12:
        objc_release(v14);
        goto LABEL_13;
      }
      v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
      objc_release(v15);
      if ( v15 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelayHost](self, "udpRelayHost"));
        -[DLWUdpSocket writePayload:host:port:](
          v14,
          "writePayload:host:port:",
          v12,
          v16,
          -[DLWTcpRelaySocket udpRelayPort](self, "udpRelayPort"));
        objc_release(v16);
        goto LABEL_12;
      }
      if ( !-[DLWTcpRelaySocket writeTcpData:](self, "writeTcpData:", v12) )
      {
        objc_release(v12);
        goto LABEL_20;
      }
LABEL_13:
      -[DLWRelaySocket setTransmit:](
        self,
        "setTransmit:",
        (char *)objc_msgSend(v12, "length") + -[DLWRelaySocket transmit](self, "transmit"));
      v9 += (__int64)objc_msgSend(v12, "length");
      objc_release(v12);
      v11 = (char *)v11 + 1;
    }
    while ( v8 != v11 );
    v17 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
            v6,
            "countByEnumeratingWithState:objects:count:",
            &v23,
            v27,
            16);
    v8 = v17;
  }
  while ( v17 );
LABEL_20:
  objc_release(v6);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket packets](self, "packets"));
  -[NSMutableArray removeAllObjects](v18, "removeAllObjects");
  objc_release(v18);
  v19 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  if ( v19 )
    goto LABEL_25;
  v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
  if ( v20 )
  {
    objc_release(v20);
    goto LABEL_24;
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  v22 = -[DLWChainSocket supportsMux](v21, "supportsMux");
  objc_release(v21);
  if ( (v22 & 1) == 0 )
  {
LABEL_24:
    v19 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWRelaySocket proxyOutBytes:](v19, "proxyOutBytes:", v9);
LABEL_25:
    objc_release(v19);
  }
}
