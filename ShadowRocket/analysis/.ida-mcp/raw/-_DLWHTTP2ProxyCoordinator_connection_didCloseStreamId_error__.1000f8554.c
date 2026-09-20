// -[DLWHTTP2ProxyCoordinator connection:didCloseStreamId:error:] @ 0x1000f8554
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didCloseStreamId:error:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        int a4,
        id a5)
{
  __int64 v5; // x21
  NSMutableDictionary *remoteStreamIds; // x20
  NSNumber *v8; // x22
  void *v9; // x20
  NSMutableDictionary *v10; // x22
  NSNumber *v11; // x23
  NSMutableDictionary *v12; // x22
  NSMutableDictionary *v13; // x22
  NSMutableDictionary *v14; // x22
  NSMutableSet *v15; // x22
  NSNumber *v16; // x23
  NSMutableSet *v17; // x22
  NSNumber *v18; // x21
  DLWHTTP2ProxyCoordinatorDelegate *v19; // x21

  v5 = *(_QWORD *)&a4;
  remoteStreamIds = self->_remoteStreamIds;
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", *(_QWORD *)&a4));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](remoteStreamIds, "objectForKeyedSubscript:", v8));
  objc_release(v8);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator remoteStreamIds](self, "remoteStreamIds"));
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
    -[NSMutableDictionary removeObjectForKey:](v10, "removeObjectForKey:", v11);
    objc_release(v11);
    objc_release(v10);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
    -[NSMutableDictionary removeObjectForKey:](v12, "removeObjectForKey:", v9);
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeResponses](self, "activeResponses"));
    -[NSMutableDictionary removeObjectForKey:](v13, "removeObjectForKey:", v9);
    objc_release(v13);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
    -[NSMutableDictionary removeObjectForKey:](v14, "removeObjectForKey:", v9);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator connectedHTTP1Streams](self, "connectedHTTP1Streams"));
    v16 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
    -[NSMutableSet removeObject:](v15, "removeObject:", v16);
    objc_release(v16);
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator sentHTTP1Requests](self, "sentHTTP1Requests"));
    v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
    -[NSMutableSet removeObject:](v17, "removeObject:", v18);
    objc_release(v18);
    objc_release(v17);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
    if ( v19 )
      -[DLWHTTP2ProxyCoordinatorDelegate coordinator:didCloseStreamId:](
        v19,
        "coordinator:didCloseStreamId:",
        self,
        objc_msgSend(v9, "intValue"));
    objc_release(v19);
  }
  objc_release(v9);
}
