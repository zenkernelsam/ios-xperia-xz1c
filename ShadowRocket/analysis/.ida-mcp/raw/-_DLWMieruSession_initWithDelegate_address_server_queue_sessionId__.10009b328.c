// -[DLWMieruSession initWithDelegate:address:server:queue:sessionId:] @ 0x10009b328 size=0x500
DLWMieruSession *__cdecl -[DLWMieruSession initWithDelegate:address:server:queue:sessionId:](
        DLWMieruSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  NSObject *v14; // x21
  DLWMieruSession *v15; // x22
  NSMutableDictionary *v16; // x0
  NSMutableDictionary *streams; // x8
  NSMutableDictionary *v18; // x0
  NSMutableDictionary *protocolStreams; // x8
  NSMutableArray *v20; // x0
  NSMutableArray *writeQueue; // x8
  void *v22; // x23
  void *v23; // x24
  DLWMieruTrafficPattern *v24; // x0
  DLWMieruTrafficPattern *trafficPattern; // x8
  const __CFString *v26; // x0
  __CFString *v27; // x24
  const __CFString *v28; // x27
  const __CFString *v29; // x25
  const __CFString *v30; // x0
  __CFString *v31; // x26
  DLWMieruCipher *v32; // x0
  DLWMieruCipher *sendCipher; // x8
  DLWMieruCipher *v34; // x0
  DLWMieruCipher *recvCipher; // x8
  DLWDispatchUDPSocket *v36; // x0
  DLWDispatchUDPSocket *udpSocket; // x8
  unsigned int v38; // w8
  DLWDispatchUDPSocket *v39; // x0
  DLWServer *v40; // x23
  NSMutableData *v41; // x0
  NSMutableData *incomingBuffer; // x8
  DLWChainSocket *v43; // x0
  DLWChainSocket *socket; // x8
  DLWChainSocket *v45; // x19
  DLWChainSocket *v46; // x0
  void *v47; // x23
  void *v48; // x24
  DLWLogger *v49; // x23
  __CFString *v50; // x0
  __CFString *v51; // x19
  __CFString *v52; // x23
  id v54; // [xsp+10h] [xbp-C0h]
  _QWORD v55[4]; // [xsp+18h] [xbp-B8h] BYREF
  id v56; // [xsp+38h] [xbp-98h]
  id v57; // [xsp+40h] [xbp-90h]
  _QWORD block[4]; // [xsp+48h] [xbp-88h] BYREF
  DLWMieruSession *v59; // [xsp+68h] [xbp-68h]
  objc_super v60; // [xsp+70h] [xbp-60h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = (NSObject *)objc_retain(a6);
  v60.receiver = self;
  v60.super_class = (Class)&OBJC_CLASS___DLWMieruSession;
  v15 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v60,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          v12,
          v13,
          v14,
          a7);
  if ( v15 )
  {
    v54 = v12;
    v16 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    streams = v15->_streams;
    v15->_streams = v16;
    objc_release(streams);
    v18 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    protocolStreams = v15->_protocolStreams;
    v15->_protocolStreams = v18;
    objc_release(protocolStreams);
    v20 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    writeQueue = v15->_writeQueue;
    v15->_writeQueue = v20;
    objc_release(writeQueue);
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "proto"));
    v15->_udpTransport = (unsigned __int8)objc_msgSend(v22, "isEqualToString:", CFSTR("udp"));
    objc_release(v22);
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "obfsParam"));
    v24 = objc_retainAutoreleasedReturnValue(
            +[DLWMieruTrafficPattern patternWithEncodedString:](
              &OBJC_CLASS___DLWMieruTrafficPattern,
              "patternWithEncodedString:",
              v23));
    trafficPattern = v15->_trafficPattern;
    v15->_trafficPattern = v24;
    objc_release(trafficPattern);
    objc_release(v23);
    if ( !v15->_trafficPattern )
    {
      v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "obfsParam"));
      v48 = objc_msgSend(v47, "length");
      objc_release(v47);
      if ( v48 )
      {
        if ( byte_100804E10 == 1 )
        {
          v49 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v49, "log:format:", 1, CFSTR("mieru traffic pattern is invalid"));
          objc_release(v49);
        }
      }
    }
    v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "user"));
    v27 = (__CFString *)v26;
    v28 = &stru_100735290;
    if ( v26 )
      v29 = v26;
    else
      v29 = &stru_100735290;
    v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "password"));
    v31 = (__CFString *)v30;
    if ( v30 )
      v28 = v30;
    v32 = (DLWMieruCipher *)objc_retainAutoreleasedReturnValue(
                              +[DLWMieruCipher clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:](
                                &OBJC_CLASS___DLWMieruCipher,
                                "clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:",
                                v29,
                                v28,
                                v15->_udpTransport,
                                v15->_trafficPattern,
                                objc_msgSend(v13, "ota")));
    sendCipher = v15->_sendCipher;
    v15->_sendCipher = v32;
    objc_release(sendCipher);
    objc_release(v31);
    objc_release(v27);
    v34 = (DLWMieruCipher *)objc_retainAutoreleasedReturnValue(-[DLWMieruCipher peerCipher](v15->_sendCipher, "peerCipher"));
    recvCipher = v15->_recvCipher;
    v15->_recvCipher = v34;
    objc_release(recvCipher);
    if ( v15->_udpTransport )
    {
      v36 = -[DLWDispatchUDPSocket initWithDelegate:queue:](
              objc_alloc(&OBJC_CLASS___DLWDispatchUDPSocket),
              "initWithDelegate:queue:",
              v15,
              v14);
      udpSocket = v15->_udpSocket;
      v15->_udpSocket = v36;
      objc_release(udpSocket);
      v38 = -[DLWDispatchUDPSocket createSocket](v15->_udpSocket, "createSocket");
      v39 = v15->_udpSocket;
      if ( v38 )
      {
        -[DLWDispatchUDPSocket setupReadWriteEvent](v39, "setupReadWriteEvent");
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_10009B828;
        block[3] = &unk_100718448;
        v59 = objc_retain(v15);
        dispatch_async(v14, block);
        v40 = (DLWServer *)v59;
      }
      else
      {
        v50 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket errorString](v39, "errorString"));
        v51 = v50;
        if ( !v50 )
          v50 = CFSTR("mieru udp socket create failed");
        v52 = objc_retain(v50);
        objc_release(v51);
        v55[0] = _NSConcreteStackBlock;
        v55[1] = 3254779904LL;
        v55[2] = sub_10009B86C;
        v55[3] = &unk_1007186A0;
        v56 = objc_retain(v15);
        v57 = v52;
        v40 = objc_retain(v52);
        dispatch_async(v14, v55);
        objc_release(v57);
        objc_release(v56);
      }
      v12 = v54;
    }
    else
    {
      v41 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
      incomingBuffer = v15->_incomingBuffer;
      v15->_incomingBuffer = v41;
      objc_release(incomingBuffer);
      v15->_incomingBufferOffset = 0;
      v43 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
              objc_alloc(&OBJC_CLASS___DLWChainSocket),
              "initWithDelegate:delegateQueue:socketQueue:",
              v15,
              v14,
              v14);
      socket = v15->_socket;
      v15->_socket = v43;
      objc_release(socket);
      v45 = v15->_socket;
      v40 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
      v46 = v45;
      v12 = v54;
      -[DLWChainSocket connectToAddress:server:withTimeout:error:](
        v46,
        "connectToAddress:server:withTimeout:error:",
        v54,
        v40,
        0,
        -1.0);
    }
    objc_release(v40);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v15;
}