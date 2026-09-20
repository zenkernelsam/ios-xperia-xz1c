// -[DLWHTTP2H1Simulator initWithQueue:uuid:] @ 0x1000ee758
DLWHTTP2H1Simulator *__cdecl -[DLWHTTP2H1Simulator initWithQueue:uuid:](
        DLWHTTP2H1Simulator *self,
        SEL a2,
        id a3,
        id a4)
{
  id v7; // x19
  id v8; // x20
  DLWHTTP2H1Simulator *v9; // x0
  DLWHTTP2H1Simulator *v10; // x21
  NSMutableDictionary *v11; // x0
  NSMutableDictionary *connections; // x8
  NSMutableSet *v13; // x0
  NSMutableSet *pendingRequests; // x8
  NSMutableArray *v15; // x0
  NSMutableArray *idleConnections; // x8
  objc_super v18; // [xsp+0h] [xbp-40h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWHTTP2H1Simulator;
  v9 = -[DLWHTTP2H1Simulator init](&v18, "init");
  v10 = v9;
  if ( v9 )
  {
    objc_storeStrong((id *)&v9->_queue, a3);
    objc_storeStrong((id *)&v10->_uuid, a4);
    v11 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    connections = v10->_connections;
    v10->_connections = v11;
    objc_release(connections);
    v13 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
    pendingRequests = v10->_pendingRequests;
    v10->_pendingRequests = v13;
    objc_release(pendingRequests);
    v15 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    idleConnections = v10->_idleConnections;
    v10->_idleConnections = v15;
    objc_release(idleConnections);
    v10->_state = 0;
    v10->_nextStreamId = 1;
    v10->_maxConnections = 100;
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}
