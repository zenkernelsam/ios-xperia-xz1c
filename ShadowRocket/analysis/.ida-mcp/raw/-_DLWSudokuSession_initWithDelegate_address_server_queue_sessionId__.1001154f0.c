// -[DLWSudokuSession initWithDelegate:address:server:queue:sessionId:] @ 0x1001154f0 size=0x24c
DLWSudokuSession *__cdecl -[DLWSudokuSession initWithDelegate:address:server:queue:sessionId:](
        DLWSudokuSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  DLWSudokuSession *v15; // x22
  NSMutableData *v16; // x0
  NSMutableData *muxIncoming; // x8
  NSMutableIndexSet *v18; // x0
  NSMutableIndexSet *openedStreamIds; // x8
  NSMutableIndexSet *v20; // x0
  NSMutableIndexSet *closingStreamIds; // x8
  NSMutableArray *v22; // x0
  NSMutableArray *pendingWrites; // x8
  DLWSudokuBackend *v24; // x0
  DLWSudokuBackend *backend; // x8
  DLWSudokuBackend *v26; // x23
  void *v27; // x24
  DLWChainSocket *v28; // x0
  DLWChainSocket *socket; // x8
  objc_super v31; // [xsp+0h] [xbp-40h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v31.receiver = self;
  v31.super_class = (Class)&OBJC_CLASS___DLWSudokuSession;
  v15 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v31,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          v12,
          v13,
          v14,
          a7);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
    muxIncoming = v15->_muxIncoming;
    v15->_muxIncoming = v16;
    objc_release(muxIncoming);
    v18 = objc_retainAutoreleasedReturnValue(+[NSMutableIndexSet indexSet](&OBJC_CLASS___NSMutableIndexSet, "indexSet"));
    openedStreamIds = v15->_openedStreamIds;
    v15->_openedStreamIds = v18;
    objc_release(openedStreamIds);
    v20 = objc_retainAutoreleasedReturnValue(+[NSMutableIndexSet indexSet](&OBJC_CLASS___NSMutableIndexSet, "indexSet"));
    closingStreamIds = v15->_closingStreamIds;
    v15->_closingStreamIds = v20;
    objc_release(closingStreamIds);
    v22 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    pendingWrites = v15->_pendingWrites;
    v15->_pendingWrites = v22;
    objc_release(pendingWrites);
    v24 = (DLWSudokuBackend *)objc_retainAutoreleasedReturnValue(
                                +[DLWSudokuBackend sessionWithServer:delegate:](
                                  &OBJC_CLASS___DLWSudokuBackend,
                                  "sessionWithServer:delegate:",
                                  v13,
                                  v15));
    backend = v15->_backend;
    v15->_backend = v24;
    objc_release(backend);
    v26 = v15->_backend;
    v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "finalHost"));
    -[DLWSudokuBackend backendConnectWithHost:onPort:isConnect:](
      v26,
      "backendConnectWithHost:onPort:isConnect:",
      v27,
      objc_msgSend(v13, "finalPort"),
      1);
    objc_release(v27);
    v28 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v15,
            v14,
            v14);
    socket = v15->_socket;
    v15->_socket = v28;
    objc_release(socket);
    -[DLWChainSocket setType:](v15->_socket, "setType:", 0);
    -[DLWChainSocket setFastOpenEnabled:](
      v15->_socket,
      "setFastOpenEnabled:",
      (unsigned int)objc_msgSend(v13, "tfo") != 0);
    -[DLWChainSocket connectToAddress:server:withTimeout:error:](
      v15->_socket,
      "connectToAddress:server:withTimeout:error:",
      v12,
      v13,
      0,
      5.0);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v15;
}