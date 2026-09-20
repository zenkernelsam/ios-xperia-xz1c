// -[DLWStreamRelaySocket tcpSocket:didReadData:withTag:] @ 0x1000fb1f4
void __cdecl -[DLWStreamRelaySocket tcpSocket:didReadData:withTag:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v7; // x19
  id v8; // x22
  DLWBackend *v9; // x21
  DLWChainSocket *v10; // x23
  unsigned __int8 v11; // w24
  DLWBackend *v12; // x21
  char v13; // w23
  DLWBackend *v14; // x23
  void *v15; // x21
  DLWBackend *v16; // x22
  unsigned int v17; // w23
  void *v18; // x22
  DLWRelaySocketDelegate *v19; // x0
  DLWRelaySocketDelegate *v20; // x22
  unsigned int v21; // w23
  DLWRelaySocketDelegate *v22; // x22
  OS_dispatch_queue *v23; // x23
  DLWRelaySocketDelegate *v24; // x22
  DLWRelaySocketDelegate *v25; // x22
  char v26; // w23
  DLWChainSocket *v27; // x22
  unsigned __int8 v28; // w23
  DLWLogger *v29; // x22
  NSString *v30; // x23
  _QWORD block[4]; // [xsp+10h] [xbp-70h] BYREF
  id v32; // [xsp+30h] [xbp-50h]
  DLWStreamRelaySocket *v33; // [xsp+38h] [xbp-48h]
  id v34; // [xsp+40h] [xbp-40h]
  __int64 v35; // [xsp+48h] [xbp-38h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  -[DLWStreamRelaySocket setReading:](self, "setReading:", 0);
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v9 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  if ( v9 && objc_msgSend(v8, "length") )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    v11 = -[DLWChainSocket supportsMux](v10, "supportsMux");
    objc_release(v10);
    objc_release(v9);
    if ( (v11 & 1) != 0 )
      goto LABEL_6;
    v9 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWBackend proxyInBytes:](v9, "proxyInBytes:", objc_msgSend(v8, "length"));
  }
  objc_release(v9);
LABEL_6:
  v35 = 0;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  v13 = objc_opt_respondsToSelector(v12, "backendReadData:state:");
  objc_release(v12);
  if ( (v13 & 1) == 0 )
  {
    v15 = v8;
    goto LABEL_12;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v14, "backendReadData:state:", v8, &v35));
  objc_release(v8);
  objc_release(v14);
  if ( v35 == 8 )
  {
    if ( byte_100804E10 == 1 )
    {
      v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
      -[DLWLogger log:format:](
        v29,
        "log:format:",
        1,
        CFSTR("stream relay socket <%@> backend requested udp switch"),
        v30);
      objc_release(v30);
      goto LABEL_25;
    }
LABEL_26:
    -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
    -[DLWStreamRelaySocket close](self, "close");
    goto LABEL_27;
  }
  if ( v35 != 4 )
  {
LABEL_12:
    if ( objc_msgSend(v15, "length") )
    {
      v19 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
      if ( v19 )
      {
        v20 = v19;
        v21 = -[DLWStreamRelaySocket handshaked](self, "handshaked");
        objc_release(v20);
        if ( v21 )
        {
          -[DLWRelaySocket setReceive:](
            self,
            "setReceive:",
            (char *)objc_msgSend(v15, "length") + -[DLWRelaySocket receive](self, "receive"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
          v23 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_1000FB5C0;
          block[3] = &unk_100718890;
          v32 = v22;
          v33 = self;
          v34 = objc_retain(v15);
          v24 = objc_retain(v22);
          dispatch_async((dispatch_queue_t)v23, block);
          objc_release(v23);
          objc_release(v34);
          objc_release(v32);
          objc_release(v24);
        }
      }
    }
    if ( (v35 & 2) == 0 )
      goto LABEL_17;
    if ( (v35 & 0x10) == 0 )
    {
      v27 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
      v28 = -[DLWChainSocket supportsMux](v27, "supportsMux");
      objc_release(v27);
      if ( (v28 & 1) == 0 )
      {
        v29 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
        -[DLWLogger fallback](v29, "fallback");
LABEL_25:
        objc_release(v29);
        goto LABEL_26;
      }
    }
    goto LABEL_26;
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  v17 = (unsigned int)-[DLWBackend backendHandshake](v16, "backendHandshake");
  objc_release(v16);
  if ( v17 )
  {
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "connectedAddress"));
    -[DLWStreamRelaySocket markHandshakeCompleteWithAddress:](self, "markHandshakeCompleteWithAddress:", v18);
    objc_release(v18);
  }
LABEL_17:
  v25 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
  v26 = v35;
  objc_release(v25);
  if ( v25 && (v26 & 2) == 0 )
    -[DLWStreamRelaySocket readRemoteData](self, "readRemoteData");
LABEL_27:
  objc_release(v15);
  objc_release(v7);
}
