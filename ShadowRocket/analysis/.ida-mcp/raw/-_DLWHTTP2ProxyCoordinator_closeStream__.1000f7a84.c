// -[DLWHTTP2ProxyCoordinator closeStream:] @ 0x1000f7a84
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2ProxyCoordinator closeStream:](DLWHTTP2ProxyCoordinator *self, SEL a2, int a3)
{
  __int64 v3; // x21
  NSMutableDictionary *v5; // x22
  NSNumber *v6; // x23
  void *v7; // x20
  NSMutableDictionary *v8; // x22
  NSNumber *v9; // x23
  NSMutableDictionary *v10; // x22
  NSNumber *v11; // x23
  NSMutableSet *v12; // x22
  NSNumber *v13; // x23
  NSMutableSet *v14; // x22
  NSNumber *v15; // x23
  NSMutableDictionary *v16; // x22
  NSNumber *v17; // x23
  NSMutableDictionary *v18; // x22
  NSNumber *v19; // x21
  DLWHTTP2UpstreamConnection *v20; // x19

  if ( self->_upstreamConnection )
  {
    v3 = *(_QWORD *)&a3;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
    v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](v5, "objectForKey:", v6));
    objc_release(v6);
    objc_release(v5);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
      v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
      -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v9);
      objc_release(v9);
      objc_release(v8);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator remoteStreamIds](self, "remoteStreamIds"));
      v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v7, "remoteStreamId")));
      -[NSMutableDictionary removeObjectForKey:](v10, "removeObjectForKey:", v11);
      objc_release(v11);
      objc_release(v10);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator connectedHTTP1Streams](self, "connectedHTTP1Streams"));
      v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v7, "remoteStreamId")));
      -[NSMutableSet removeObject:](v12, "removeObject:", v13);
      objc_release(v13);
      objc_release(v12);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator sentHTTP1Requests](self, "sentHTTP1Requests"));
      v15 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v7, "remoteStreamId")));
      -[NSMutableSet removeObject:](v14, "removeObject:", v15);
      objc_release(v15);
      objc_release(v14);
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
    v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    -[NSMutableDictionary removeObjectForKey:](v16, "removeObjectForKey:", v17);
    objc_release(v17);
    objc_release(v16);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeResponses](self, "activeResponses"));
    v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    -[NSMutableDictionary removeObjectForKey:](v18, "removeObjectForKey:", v19);
    objc_release(v19);
    objc_release(v18);
    if ( v7 )
    {
      if ( (unsigned int)objc_msgSend(v7, "remoteStreamId") != -1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
        -[DLWHTTP2UpstreamConnection closeStream:errorCode:](
          v20,
          "closeStream:errorCode:",
          objc_msgSend(v7, "remoteStreamId"),
          0);
        objc_release(v20);
      }
    }
    objc_release(v7);
  }
}
