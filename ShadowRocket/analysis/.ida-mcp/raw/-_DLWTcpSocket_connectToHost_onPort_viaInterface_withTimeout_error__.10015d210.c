// -[DLWTcpSocket connectToHost:onPort:viaInterface:withTimeout:error:] @ 0x10015d210
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTcpSocket connectToHost:onPort:viaInterface:withTimeout:error:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned int a5,
        double a6,
        id *a7)
{
  void *v9; // x23
  __int64 v10; // x21
  id v12; // x19
  int v13; // w0
  unsigned __int8 v14; // w20
  DLWMuxSocket *v15; // x23
  DLWServer *v16; // x24
  OS_dispatch_queue *v17; // x25
  DLWMuxSocket *v18; // x23
  _BOOL8 v19; // x23
  DLWMuxSocket *v20; // x24
  id v21; // x23
  DLWMuxSocket *v22; // x24
  DLWMuxSocket *v23; // x0
  DLWQuicSocket *v24; // x23
  OS_dispatch_queue *v25; // x24
  OS_dispatch_queue *v26; // x25
  DLWQuicSocket *v27; // x23
  id v28; // x23
  DLWQuicSocket *v29; // x24
  DLWMuxSocket *v30; // x22
  unsigned __int8 v31; // w0
  DLWTcpSocketDelegate *v32; // x24
  char v33; // w25
  DLWTcpSocketDelegate *v34; // x25
  DLWMuxSocket *v35; // x24
  DLWMuxSocket *v36; // x0
  id v37; // x2
  __int64 v38; // x3
  void *v39; // x4
  DLWInterfaceManager *v40; // x23
  void *v41; // x24
  DLWMuxSocket *v42; // x0
  void *v44; // x25
  DLWServer *v45; // x26
  id v46; // x27
  void *v47; // x0
  NSObject *v48; // x22
  nw_endpoint_t v49; // x0
  void *v50; // x28
  nw_endpoint_t host; // x21
  char port[8]; // [xsp+10h] [xbp-70h] BYREF

  v9 = *(void **)&a5;
  v10 = a4;
  v12 = objc_retain(a3);
  v13 = -[DLWTcpSocket type](self, "type");
  if ( v13 <= 2 )
  {
    if ( v13 != 1 )
    {
      if ( v13 != 2 )
        goto LABEL_15;
      v15 = objc_alloc(&OBJC_CLASS___DLWMuxSocket);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
      v18 = -[DLWMuxSocket initWithServer:delegate:delegateQueue:](
              v15,
              "initWithServer:delegate:delegateQueue:",
              v16,
              self,
              v17);
      -[DLWTcpSocket setMux:](self, "setMux:", v18);
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
      v19 = -[DLWTcpSocket isDatagram](self, "isDatagram");
      v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
      -[DLWMuxSocket setDatagram:](v20, "setDatagram:", v19);
      objc_release(v20);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket userData](self, "userData"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
      -[DLWMuxSocket setUserData:](v22, "setUserData:", v21);
      objc_release(v22);
      objc_release(v21);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_12:
      v30 = v23;
      v31 = -[DLWMuxSocket connectToHost:onPort:withTimeout:error:](
              v23,
              "connectToHost:onPort:withTimeout:error:",
              v12,
              v10,
              a7,
              a6);
LABEL_18:
      v14 = v31;
      v42 = v30;
LABEL_19:
      objc_release(v42);
      goto LABEL_20;
    }
    v32 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](self, "delegate"));
    v33 = objc_opt_respondsToSelector(v32, "tlsSettingsForTcpSocket:");
    objc_release(v32);
    if ( (v33 & 1) != 0 )
    {
      v34 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](self, "delegate"));
      v35 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocketDelegate tlsSettingsForTcpSocket:](v34, "tlsSettingsForTcpSocket:", self));
      objc_release(v34);
    }
    else
    {
      v35 = 0;
    }
    if ( !-[DLWMuxSocket count](v35, "count") )
      goto LABEL_30;
    v44 = objc_retainAutoreleasedReturnValue(
            -[DLWMuxSocket objectForKeyedSubscript:](
              v35,
              "objectForKeyedSubscript:",
              CFSTR("GCDAsyncSocketXTLSVersion")));
    if ( !(unsigned int)objc_msgSend(v44, "intValue") )
    {
      v45 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
      v46 = objc_retainAutoreleasedReturnValue(-[DLWServer fragment](v45, "fragment"));
      if ( !objc_msgSend(v46, "count") )
      {
        v47 = objc_retainAutoreleasedReturnValue(
                -[DLWMuxSocket objectForKeyedSubscript:](
                  v35,
                  "objectForKeyedSubscript:",
                  CFSTR("GCDAsyncSocketRealityPublicKey")));
        if ( !v47 )
        {
          v47 = objc_retainAutoreleasedReturnValue(
                  -[DLWMuxSocket objectForKeyedSubscript:](
                    v35,
                    "objectForKeyedSubscript:",
                    CFSTR("GCDAsyncSocketSSLECHConfig")));
          if ( !v47 )
          {
            v50 = objc_retainAutoreleasedReturnValue(
                    -[DLWMuxSocket objectForKeyedSubscript:](
                      v35,
                      "objectForKeyedSubscript:",
                      CFSTR("GCDAsyncSocketShadowTLSPeerName")));
            objc_release(v50);
            objc_release(v46);
            objc_release(v45);
            objc_release(v44);
            if ( !v50 )
            {
              __sprintf_chk(port, 0, 8u, "%hu", v10);
              host = nw_endpoint_create_host(
                       (const char *)objc_msgSend(objc_retainAutorelease(v12), "UTF8String"),
                       port);
              v14 = -[DLWTcpSocket nw_connectToEndpoint:tlsSettings:withTimeout:error:](
                      self,
                      "nw_connectToEndpoint:tlsSettings:withTimeout:error:",
                      host,
                      v35,
                      a7,
                      a6);
              v49 = host;
              goto LABEL_31;
            }
LABEL_30:
            -[DLWTcpSocket setType:](self, "setType:", 0);
            -[DLWTcpSocket setPreferOpenSSL:](self, "setPreferOpenSSL:", 1);
            v48 = (NSObject *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
            v14 = (unsigned __int8)-[NSObject connectToHost:onPort:viaInterface:withTimeout:error:](
                                     v48,
                                     "connectToHost:onPort:viaInterface:withTimeout:error:",
                                     v12,
                                     v10,
                                     v9,
                                     a7,
                                     a6);
            v49 = v48;
LABEL_31:
            objc_release(v49);
            v42 = v35;
            goto LABEL_19;
          }
        }
        objc_release(v47);
      }
      objc_release(v46);
      objc_release(v45);
    }
    objc_release(v44);
    goto LABEL_30;
  }
  if ( v13 == 3 )
  {
    if ( !-[DLWTcpSocket shouldUseLwipSocketForRaw](self, "shouldUseLwipSocketForRaw") )
    {
      v40 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
      v41 = (void *)-[DLWInterfaceManager utunIndex](v40, "utunIndex");
      objc_release(v40);
      v36 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
      v30 = v36;
      v37 = v12;
      v38 = v10;
      v39 = v41;
      goto LABEL_17;
    }
    v23 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureLwipSocket](self, "ensureLwipSocket"));
    goto LABEL_12;
  }
  if ( v13 == 4 )
  {
    v24 = objc_alloc(&OBJC_CLASS___DLWQuicSocket);
    v25 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
    v27 = -[DLWQuicSocket initWithDelegate:delegateQueue:socketQueue:](
            v24,
            "initWithDelegate:delegateQueue:socketQueue:",
            self,
            v25,
            v26);
    -[DLWTcpSocket setQuic:](self, "setQuic:", v27);
    objc_release(v27);
    objc_release(v26);
    objc_release(v25);
    v28 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket userData](self, "userData"));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    -[DLWQuicSocket setUserData:](v29, "setUserData:", v28);
    objc_release(v29);
    objc_release(v28);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    goto LABEL_12;
  }
  if ( v13 != 5 )
  {
LABEL_15:
    v36 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
    v30 = v36;
    v37 = v12;
    v38 = v10;
    v39 = v9;
LABEL_17:
    v31 = -[DLWMuxSocket connectToHost:onPort:viaInterface:withTimeout:error:](
            v36,
            "connectToHost:onPort:viaInterface:withTimeout:error:",
            v37,
            v38,
            v39,
            a7,
            a6);
    goto LABEL_18;
  }
  v14 = -[DLWTcpSocket tun_connectToHost:onPort:withTimeout:error:](
          self,
          "tun_connectToHost:onPort:withTimeout:error:",
          v12,
          v10,
          a7,
          a6);
LABEL_20:
  objc_release(v12);
  return v14;
}
