// -[DLWHTTP2UpstreamBase initWithQueue:uuid:] @ 0x10007fe8c
DLWHTTP2UpstreamBase *__cdecl -[DLWHTTP2UpstreamBase initWithQueue:uuid:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        id a3,
        id a4)
{
  id v7; // x19
  id v8; // x20
  DLWHTTP2UpstreamBase *v9; // x0
  DLWHTTP2UpstreamBase *v10; // x21
  DLWChainSocket *v11; // x0
  DLWChainSocket *socket; // x8
  NSMutableData *v13; // x0
  NSMutableData *pendingProxyData; // x8
  objc_super v16; // [xsp+0h] [xbp-40h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamBase;
  v9 = -[DLWHTTP2UpstreamBase init](&v16, "init");
  v10 = v9;
  if ( v9 )
  {
    objc_storeStrong((id *)&v9->_queue, a3);
    objc_storeStrong((id *)&v10->_uuid, a4);
    v11 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v10,
            v7,
            v7);
    socket = v10->_socket;
    v10->_socket = v11;
    objc_release(socket);
    v13 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    pendingProxyData = v10->_pendingProxyData;
    v10->_pendingProxyData = v13;
    objc_release(pendingProxyData);
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}
