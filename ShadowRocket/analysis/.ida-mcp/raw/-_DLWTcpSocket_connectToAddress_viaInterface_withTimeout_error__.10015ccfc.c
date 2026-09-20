// -[DLWTcpSocket connectToAddress:viaInterface:withTimeout:error:] @ 0x10015ccfc
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTcpSocket connectToAddress:viaInterface:withTimeout:error:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        double a5,
        id *a6)
{
  void *v8; // x22
  id v10; // x19
  int v11; // w0
  bool v12; // w20
  DLWMuxSocket *v13; // x22
  DLWServer *v14; // x23
  OS_dispatch_queue *v15; // x24
  DLWMuxSocket *v16; // x22
  _BOOL8 v17; // x22
  DLWMuxSocket *v18; // x23
  id v19; // x22
  DLWMuxSocket *v20; // x23
  DLWMuxSocket *v21; // x0
  DLWQuicSocket *v22; // x22
  OS_dispatch_queue *v23; // x23
  OS_dispatch_queue *v24; // x24
  DLWQuicSocket *v25; // x22
  id v26; // x22
  DLWQuicSocket *v27; // x23
  DLWMuxSocket *v28; // x21
  unsigned __int8 v29; // w0
  DLWTcpSocketDelegate *v30; // x23
  char v31; // w24
  DLWTcpSocketDelegate *v32; // x24
  DLWMuxSocket *v33; // x23
  DLWMuxSocket *v34; // x0
  id v35; // x2
  void *v36; // x3
  DLWInterfaceManager *v37; // x22
  void *v38; // x23
  DLWMuxSocket *v39; // x0
  void *v41; // x24
  DLWServer *v42; // x25
  id v43; // x26
  void *v44; // x0
  nw_endpoint_t address; // x24
  unsigned __int8 v46; // w0
  void *v47; // x27

  v8 = *(void **)&a4;
  v10 = objc_retain(a3);
  v11 = -[DLWTcpSocket type](self, "type");
  if ( v11 <= 2 )
  {
    if ( v11 != 1 )
    {
      if ( v11 != 2 )
        goto LABEL_15;
      v13 = objc_alloc(&OBJC_CLASS___DLWMuxSocket);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
      v16 = -[DLWMuxSocket initWithServer:delegate:delegateQueue:](
              v13,
              "initWithServer:delegate:delegateQueue:",
              v14,
              self,
              v15);
      -[DLWTcpSocket setMux:](self, "setMux:", v16);
      objc_release(v16);
      objc_release(v15);
      objc_release(v14);
      v17 = -[DLWTcpSocket isDatagram](self, "isDatagram");
      v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
      -[DLWMuxSocket setDatagram:](v18, "setDatagram:", v17);
      objc_release(v18);
      v19 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket userData](self, "userData"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
      -[DLWMuxSocket setUserData:](v20, "setUserData:", v19);
      objc_release(v20);
      objc_release(v19);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_12:
      v28 = v21;
      v29 = -[DLWMuxSocket connectToAddress:withTimeout:error:](v21, "connectToAddress:withTimeout:error:", v10, a6, a5);
LABEL_18:
      v12 = v29;
      v39 = v28;
LABEL_19:
      objc_release(v39);
      goto LABEL_20;
    }
    v30 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](self, "delegate"));
    v31 = objc_opt_respondsToSelector(v30, "tlsSettingsForTcpSocket:");
    objc_release(v30);
    if ( (v31 & 1) != 0 )
    {
      v32 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](self, "delegate"));
      v33 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocketDelegate tlsSettingsForTcpSocket:](v32, "tlsSettingsForTcpSocket:", self));
      objc_release(v32);
    }
    else
    {
      v33 = 0;
    }
    if ( !-[DLWMuxSocket count](v33, "count") )
      goto LABEL_30;
    v41 = objc_retainAutoreleasedReturnValue(
            -[DLWMuxSocket objectForKeyedSubscript:](
              v33,
              "objectForKeyedSubscript:",
              CFSTR("GCDAsyncSocketXTLSVersion")));
    if ( !(unsigned int)objc_msgSend(v41, "intValue") )
    {
      v42 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
      v43 = objc_retainAutoreleasedReturnValue(-[DLWServer fragment](v42, "fragment"));
      if ( !objc_msgSend(v43, "count") )
      {
        v44 = objc_retainAutoreleasedReturnValue(
                -[DLWMuxSocket objectForKeyedSubscript:](
                  v33,
                  "objectForKeyedSubscript:",
                  CFSTR("GCDAsyncSocketRealityPublicKey")));
        if ( !v44 )
        {
          v44 = objc_retainAutoreleasedReturnValue(
                  -[DLWMuxSocket objectForKeyedSubscript:](
                    v33,
                    "objectForKeyedSubscript:",
                    CFSTR("GCDAsyncSocketSSLECHConfig")));
          if ( !v44 )
          {
            v47 = objc_retainAutoreleasedReturnValue(
                    -[DLWMuxSocket objectForKeyedSubscript:](
                      v33,
                      "objectForKeyedSubscript:",
                      CFSTR("GCDAsyncSocketShadowTLSPeerName")));
            objc_release(v47);
            objc_release(v43);
            objc_release(v42);
            objc_release(v41);
            if ( !v47 )
            {
              address = nw_endpoint_create_address((const sockaddr *)objc_msgSend(objc_retainAutorelease(v10), "bytes"));
              v46 = -[DLWTcpSocket nw_connectToEndpoint:tlsSettings:withTimeout:error:](
                      self,
                      "nw_connectToEndpoint:tlsSettings:withTimeout:error:",
                      address,
                      v33,
                      a6,
                      a5);
              goto LABEL_31;
            }
LABEL_30:
            -[DLWTcpSocket setType:](self, "setType:", 0);
            -[DLWTcpSocket setPreferOpenSSL:](self, "setPreferOpenSSL:", 1);
            address = (nw_endpoint_t)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
            v46 = (unsigned __int8)-[NSObject connectToAddress:viaInterface:withTimeout:error:](
                                     address,
                                     "connectToAddress:viaInterface:withTimeout:error:",
                                     v10,
                                     v8,
                                     a6,
                                     a5);
LABEL_31:
            v12 = v46;
            objc_release(address);
            v39 = v33;
            goto LABEL_19;
          }
        }
        objc_release(v44);
      }
      objc_release(v43);
      objc_release(v42);
    }
    objc_release(v41);
    goto LABEL_30;
  }
  if ( v11 == 3 )
  {
    if ( !-[DLWTcpSocket shouldUseLwipSocketForRaw](self, "shouldUseLwipSocketForRaw") )
    {
      v37 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
      v38 = (void *)-[DLWInterfaceManager utunIndex](v37, "utunIndex");
      objc_release(v37);
      v34 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
      v28 = v34;
      v35 = v10;
      v36 = v38;
      goto LABEL_17;
    }
    v21 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureLwipSocket](self, "ensureLwipSocket"));
    goto LABEL_12;
  }
  if ( v11 == 4 )
  {
    v22 = objc_alloc(&OBJC_CLASS___DLWQuicSocket);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
    v25 = -[DLWQuicSocket initWithDelegate:delegateQueue:socketQueue:](
            v22,
            "initWithDelegate:delegateQueue:socketQueue:",
            self,
            v23,
            v24);
    -[DLWTcpSocket setQuic:](self, "setQuic:", v25);
    objc_release(v25);
    objc_release(v24);
    objc_release(v23);
    v26 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket userData](self, "userData"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    -[DLWQuicSocket setUserData:](v27, "setUserData:", v26);
    objc_release(v27);
    objc_release(v26);
    v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    goto LABEL_12;
  }
  if ( v11 != 5 )
  {
LABEL_15:
    v34 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
    v28 = v34;
    v35 = v10;
    v36 = v8;
LABEL_17:
    v29 = -[DLWMuxSocket connectToAddress:viaInterface:withTimeout:error:](
            v34,
            "connectToAddress:viaInterface:withTimeout:error:",
            v35,
            v36,
            a6,
            a5);
    goto LABEL_18;
  }
  v12 = -[DLWTcpSocket tun_connectToAddress:withTimeout:error:](
          self,
          "tun_connectToAddress:withTimeout:error:",
          v10,
          a6,
          a5);
LABEL_20:
  objc_release(v10);
  return v12;
}
