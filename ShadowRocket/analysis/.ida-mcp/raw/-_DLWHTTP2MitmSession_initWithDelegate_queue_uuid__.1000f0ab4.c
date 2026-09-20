// -[DLWHTTP2MitmSession initWithDelegate:queue:uuid:] @ 0x1000f0ab4 size=0x1ac
DLWHTTP2MitmSession *__cdecl -[DLWHTTP2MitmSession initWithDelegate:queue:uuid:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v9; // x19
  id v10; // x20
  id v11; // x21
  DLWHTTP2MitmSession *v12; // x0
  DLWHTTP2MitmSession *v13; // x22
  DLWHTTP2ProxyCoordinator *v14; // x0
  DLWHTTP2ProxyCoordinator *coordinator; // x8
  DLWHTTP2FrameCodec *v16; // x0
  DLWHTTP2FrameCodec *codec; // x8
  NSMutableDictionary *v18; // x0
  NSMutableDictionary *streamContexts; // x8
  NSMutableData *v20; // x0
  NSMutableData *pendingClientData; // x8
  DLWHTTP2ScriptHandler *v22; // x0
  DLWHTTP2ScriptHandler *scriptHandler; // x8
  objc_super v25; // [xsp+0h] [xbp-50h] BYREF

  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v11 = objc_retain(a5);
  v25.receiver = self;
  v25.super_class = (Class)&OBJC_CLASS___DLWHTTP2MitmSession;
  v12 = -[DLWHTTP2MitmSession init](&v25, "init");
  v13 = v12;
  if ( v12 )
  {
    objc_storeStrong((id *)&v12->_queue, a4);
    objc_storeStrong((id *)&v13->_delegate, a3);
    v14 = -[DLWHTTP2ProxyCoordinator initWithQueue:uuid:](
            objc_alloc(&OBJC_CLASS___DLWHTTP2ProxyCoordinator),
            "initWithQueue:uuid:",
            v13->_queue,
            v11);
    coordinator = v13->_coordinator;
    v13->_coordinator = v14;
    objc_release(coordinator);
    -[DLWHTTP2ProxyCoordinator setDelegate:](v13->_coordinator, "setDelegate:", v13);
    v16 = -[DLWHTTP2FrameCodec initWithIsServer:delegate:](
            objc_alloc(&OBJC_CLASS___DLWHTTP2FrameCodec),
            "initWithIsServer:delegate:",
            1,
            v13);
    codec = v13->_codec;
    v13->_codec = v16;
    objc_release(codec);
    v13->_state = 0;
    *(_WORD *)&v13->_isUpstreamConnecting = 0;
    v13->_needsConnectionPreface = 1;
    v18 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    streamContexts = v13->_streamContexts;
    v13->_streamContexts = v18;
    objc_release(streamContexts);
    v20 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    pendingClientData = v13->_pendingClientData;
    v13->_pendingClientData = v20;
    objc_release(pendingClientData);
    objc_storeStrong((id *)&v13->_uuid, a5);
    v22 = -[DLWHTTP2ScriptHandler initWithQueue:uuid:](
            objc_alloc(&OBJC_CLASS___DLWHTTP2ScriptHandler),
            "initWithQueue:uuid:",
            v13->_queue,
            v11);
    scriptHandler = v13->_scriptHandler;
    v13->_scriptHandler = v22;
    objc_release(scriptHandler);
  }
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  return v13;
}