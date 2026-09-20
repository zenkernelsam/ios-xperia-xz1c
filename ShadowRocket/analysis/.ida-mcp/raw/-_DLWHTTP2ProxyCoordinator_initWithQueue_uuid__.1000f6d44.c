// -[DLWHTTP2ProxyCoordinator initWithQueue:uuid:] @ 0x1000f6d44
DLWHTTP2ProxyCoordinator *__cdecl -[DLWHTTP2ProxyCoordinator initWithQueue:uuid:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        id a4)
{
  id v7; // x19
  id v8; // x20
  DLWHTTP2ProxyCoordinator *v9; // x0
  DLWHTTP2ProxyCoordinator *v10; // x21
  DLWHTTP2UpstreamConnection *v11; // x0
  DLWHTTP2UpstreamConnection *upstreamConnection; // x8
  NSMutableDictionary *v13; // x0
  NSMutableDictionary *remoteStreamIds; // x8
  NSMutableDictionary *v15; // x0
  NSMutableDictionary *pendingRequests; // x8
  NSMutableDictionary *v17; // x0
  NSMutableDictionary *activeRequests; // x8
  NSMutableDictionary *v19; // x0
  NSMutableDictionary *activeResponses; // x8
  NSMutableSet *v21; // x0
  NSMutableSet *connectedHTTP1Streams; // x8
  NSMutableSet *v23; // x0
  NSMutableSet *sentHTTP1Requests; // x8
  objc_super v26; // [xsp+0h] [xbp-30h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v26.receiver = self;
  v26.super_class = (Class)&OBJC_CLASS___DLWHTTP2ProxyCoordinator;
  v9 = -[DLWHTTP2ProxyCoordinator init](&v26, "init");
  v10 = v9;
  if ( v9 )
  {
    objc_storeStrong((id *)&v9->_queue, a3);
    v11 = -[DLWHTTP2UpstreamConnection initWithQueue:uuid:](
            objc_alloc(&OBJC_CLASS___DLWHTTP2UpstreamConnection),
            "initWithQueue:uuid:",
            v7,
            v8);
    upstreamConnection = v10->_upstreamConnection;
    v10->_upstreamConnection = v11;
    objc_release(upstreamConnection);
    -[DLWHTTP2UpstreamConnection setDelegate:](v10->_upstreamConnection, "setDelegate:", v10);
    v13 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    remoteStreamIds = v10->_remoteStreamIds;
    v10->_remoteStreamIds = v13;
    objc_release(remoteStreamIds);
    v15 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    pendingRequests = v10->_pendingRequests;
    v10->_pendingRequests = v15;
    objc_release(pendingRequests);
    v17 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    activeRequests = v10->_activeRequests;
    v10->_activeRequests = v17;
    objc_release(activeRequests);
    v19 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    activeResponses = v10->_activeResponses;
    v10->_activeResponses = v19;
    objc_release(activeResponses);
    v21 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
    connectedHTTP1Streams = v10->_connectedHTTP1Streams;
    v10->_connectedHTTP1Streams = v21;
    objc_release(connectedHTTP1Streams);
    v23 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
    sentHTTP1Requests = v10->_sentHTTP1Requests;
    v10->_sentHTTP1Requests = v23;
    objc_release(sentHTTP1Requests);
    v10->_isConnected = 0;
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}
