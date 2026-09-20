// -[DLWTcpRelaySocket tcpSocket:didReadData:withTag:] @ 0x1000b664c
void __cdecl -[DLWTcpRelaySocket tcpSocket:didReadData:withTag:](
        DLWTcpRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v7; // x19
  id v8; // x23
  DLWChainSocket *v9; // x21
  unsigned __int8 v10; // w22
  DLWNetworkUsage *v11; // x21
  DLWBackend *v12; // x21
  char v13; // w22
  DLWBackend *v14; // x22
  id v15; // x21
  DLWBackend *v16; // x22
  unsigned int v17; // w23
  DLWServer *v18; // x22
  void *v19; // x22
  NSMutableArray *v20; // x22
  void *v21; // x23
  id v22; // x22
  DLWServer *v23; // x24
  id v24; // x23
  DLWServer *v25; // x25
  void *v26; // x24
  DLWLogger *v27; // x25
  NSString *v28; // x26
  id v29; // x24
  NSString *v30; // x25
  OS_dispatch_queue *v31; // x27
  DLWRelaySocket *v32; // x26
  DLWRelaySocket *v33; // x26
  DLWRelaySocketDelegate *v34; // x21
  DLWRelaySocketDelegate *v35; // x22
  DLWRelay *v36; // x21
  DLWRelay *v37; // x21
  void *v38; // x24
  id v39; // x25
  OS_dispatch_queue *v40; // x24
  DLWUdpSocket *v41; // x0
  DLWChainSocket *v42; // x22
  unsigned __int8 v43; // w23
  DLWBackend *v44; // x22
  DLWBackend *v45; // x22
  DLWBackend *v46; // x22
  DLWUdpSocket *v47; // x26
  OS_dispatch_queue *v48; // x27
  DLWUdpSocket *v49; // x26
  DLWRelaySocketDelegate *v50; // x22
  char v51; // w23
  DLWBackend *v52; // x24
  id v53; // x23
  DLWRelay *v54; // x24
  DLWRelay *v55; // x24
  void *v56; // x25
  id v57; // x26
  OS_dispatch_queue *v58; // x24
  DLWBackend *v59; // x24
  _QWORD v60[4]; // [xsp+30h] [xbp-100h] BYREF
  id v61; // [xsp+50h] [xbp-E0h]
  DLWTcpRelaySocket *v62; // [xsp+58h] [xbp-D8h]
  id v63; // [xsp+60h] [xbp-D0h]
  id v64; // [xsp+68h] [xbp-C8h] BYREF
  _QWORD block[4]; // [xsp+70h] [xbp-C0h] BYREF
  id v66; // [xsp+90h] [xbp-A0h]
  DLWTcpRelaySocket *v67; // [xsp+98h] [xbp-98h]
  id v68; // [xsp+A0h] [xbp-90h]
  id v69; // [xsp+A8h] [xbp-88h] BYREF
  id v70; // [xsp+B0h] [xbp-80h] BYREF
  unsigned __int16 v71; // [xsp+BEh] [xbp-72h] BYREF
  __int64 v72; // [xsp+C0h] [xbp-70h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  -[DLWTcpRelaySocket setReading:](self, "setReading:", 0);
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWTimerRelaySocket updateIdle](self, "updateIdle");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  v10 = -[DLWChainSocket supportsMux](v9, "supportsMux");
  objc_release(v9);
  if ( (v10 & 1) == 0 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v11, "proxyInBytes:", objc_msgSend(v8, "length"));
    objc_release(v11);
  }
  v72 = 0;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  v13 = objc_opt_respondsToSelector(v12, "backendReadData:state:");
  objc_release(v12);
  if ( (v13 & 1) == 0 )
  {
LABEL_14:
    if ( v8 )
    {
      v34 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
      objc_release(v34);
      if ( v34 )
      {
        v35 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
        if ( objc_msgSend(v8, "length") )
        {
          -[DLWRelaySocket setReceive:](
            self,
            "setReceive:",
            (char *)objc_msgSend(v8, "length") + -[DLWRelaySocket receive](self, "receive"));
          v36 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
          objc_release(v36);
          if ( v36 )
          {
            v37 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
            v69 = 0;
            v38 = objc_retainAutoreleasedReturnValue(-[DLWRelay decryptData:host:port:](v37, "decryptData:host:port:", v8, &v69, &v71));
            v39 = objc_retain(v69);
            objc_release(v8);
            objc_release(v37);
            objc_release(v39);
            v8 = v38;
          }
          v40 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_1000B6EF8;
          block[3] = &unk_100718890;
          v66 = objc_retain(v35);
          v67 = self;
          v15 = objc_retain(v8);
          v68 = v15;
          dispatch_async((dispatch_queue_t)v40, block);
          objc_release(v40);
          objc_release(v68);
          objc_release(v66);
        }
        else
        {
          v15 = v8;
        }
        v41 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
        if ( v41
          || (v41 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"))) != 0 )
        {
          objc_release(v41);
        }
        else if ( -[DLWTcpRelaySocket relaySegment](self, "relaySegment") )
        {
          v52 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
          v53 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadNextDatagram](v52, "backendReadNextDatagram"));
          objc_release(v52);
          while ( v53 )
          {
            if ( objc_msgSend(v53, "length") )
            {
              -[DLWRelaySocket setReceive:](
                self,
                "setReceive:",
                (char *)objc_msgSend(v53, "length") + -[DLWRelaySocket receive](self, "receive"));
              v54 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
              objc_release(v54);
              if ( v54 )
              {
                v55 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
                v64 = 0;
                v56 = objc_retainAutoreleasedReturnValue(-[DLWRelay decryptData:host:port:](v55, "decryptData:host:port:", v53, &v64, &v71));
                v57 = objc_retain(v64);
                objc_release(v53);
                objc_release(v55);
                objc_release(v57);
                v53 = v56;
              }
              v58 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
              v60[0] = _NSConcreteStackBlock;
              v60[1] = 3254779904LL;
              v60[2] = sub_1000B6F2C;
              v60[3] = &unk_100718890;
              v61 = objc_retain(v35);
              v62 = self;
              v53 = objc_retain(v53);
              v63 = v53;
              dispatch_async((dispatch_queue_t)v58, v60);
              objc_release(v58);
              objc_release(v63);
              objc_release(v61);
            }
            objc_release(v53);
            v59 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
            v53 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadNextDatagram](v59, "backendReadNextDatagram"));
            objc_release(v59);
          }
        }
        objc_release(v35);
      }
      else
      {
        v15 = v8;
      }
    }
    else
    {
      v15 = 0;
    }
    if ( (v72 & 2) != 0 )
    {
      if ( (v72 & 0x10) == 0 )
      {
        v42 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
        v43 = -[DLWChainSocket supportsMux](v42, "supportsMux");
        objc_release(v42);
        if ( (v43 & 1) == 0 )
        {
          v44 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
          -[DLWBackend fallback](v44, "fallback");
          objc_release(v44);
        }
      }
      v45 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
      objc_release(v45);
      if ( v45 )
      {
        v46 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
        -[DLWBackend setDelegate:](v46, "setDelegate:", 0);
        objc_release(v46);
        -[DLWTcpRelaySocket setBackend:](self, "setBackend:", 0);
      }
      -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
      -[DLWTcpRelaySocket close](self, "close");
    }
    goto LABEL_36;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v14, "backendReadData:state:", v8, &v72));
  objc_release(v8);
  objc_release(v14);
  if ( v72 != 8 )
  {
    if ( v72 == 4 )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
      v17 = (unsigned int)-[DLWBackend backendHandshake](v16, "backendHandshake");
      objc_release(v16);
      if ( v17 )
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
        -[DLWServer setFails:](v18, "setFails:", 0);
        objc_release(v18);
        -[DLWTcpRelaySocket setHandshaked:](self, "setHandshaked:", 1);
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "connectedAddress"));
        -[DLWRelaySocket notifyDelegateDidConnectToAddress:](self, "notifyDelegateDidConnectToAddress:", v19);
        objc_release(v19);
        v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket packets](self, "packets"));
        v21 = -[NSMutableArray count](v20, "count");
        objc_release(v20);
        if ( v21 )
          -[DLWTcpRelaySocket sendPendingPackets](self, "sendPendingPackets");
      }
      goto LABEL_36;
    }
    v8 = v15;
    goto LABEL_14;
  }
  v70 = 0;
  +[GCDAsyncSocket getHost:port:fromAddress:](
    &OBJC_CLASS___GCDAsyncSocket,
    "getHost:port:fromAddress:",
    &v70,
    &v71,
    v15);
  v22 = objc_retain(v70);
  v23 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  v24 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v23, "finalHost"));
  objc_release(v23);
  v25 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  v26 = (void *)-[DLWServer finalPort](v25, "finalPort");
  objc_release(v25);
  if ( byte_100804E10 == 1 )
  {
    v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v28 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    -[DLWLogger log:format:](
      v27,
      "log:format:",
      3,
      CFSTR("relay socket <%@> tcp socket %@:%hu switch to udp socket => %@:%hu"),
      v28,
      v24,
      v26,
      v22,
      v71);
    objc_release(v28);
    objc_release(v27);
  }
  v29 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelayForwardServer](self, "udpRelayForwardServer"));
  v30 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v24, v71));
  if ( v29 )
  {
    -[DLWTcpRelaySocket setUdpRelayHost:](self, "setUdpRelayHost:", v24);
    -[DLWTcpRelaySocket setUdpRelayPort:](self, "setUdpRelayPort:", v71);
    v31 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    v32 = objc_retainAutoreleasedReturnValue(
            +[DLWRelaySocket socketWithServer:socketId:delegate:queue:](
              &OBJC_CLASS___DLWRelaySocket,
              "socketWithServer:socketId:delegate:queue:",
              v29,
              v30,
              self,
              v31));
    -[DLWTcpRelaySocket setUdpRelaySocket:](self, "setUdpRelaySocket:", v32);
    objc_release(v32);
    objc_release(v31);
    v33 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
    -[DLWRelaySocket connectToHost:port:](v33, "connectToHost:port:", v24, v71);
    objc_release(v33);
  }
  else
  {
    v47 = objc_alloc(&OBJC_CLASS___DLWUdpSocket);
    v48 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    v49 = -[DLWUdpSocket initWithSocketId:delegate:queue:](v47, "initWithSocketId:delegate:queue:", v30, self, v48);
    -[DLWTcpRelaySocket setUdpSocket:](self, "setUdpSocket:", v49);
    objc_release(v49);
    objc_release(v48);
    -[DLWRelaySocket lookupHost:port:](self, "lookupHost:port:", v24, v71);
  }
  objc_release(v30);
  objc_release(v29);
  objc_release(v24);
  objc_release(v22);
LABEL_36:
  v50 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
  v51 = v72;
  objc_release(v50);
  if ( v50 && (v51 & 0xA) == 0 )
    -[DLWTcpRelaySocket readRemoteData](self, "readRemoteData");
  objc_release(v15);
  objc_release(v7);
}
