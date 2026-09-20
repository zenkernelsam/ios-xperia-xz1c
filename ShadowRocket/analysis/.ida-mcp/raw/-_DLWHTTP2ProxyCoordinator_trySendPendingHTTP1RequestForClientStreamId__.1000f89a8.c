// -[DLWHTTP2ProxyCoordinator trySendPendingHTTP1RequestForClientStreamId:] @ 0x1000f89a8
void __cdecl -[DLWHTTP2ProxyCoordinator trySendPendingHTTP1RequestForClientStreamId:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  NSMutableDictionary *v7; // x22
  NSNumber *v8; // x22
  NSMutableSet *v9; // x23
  unsigned int v10; // w24
  NSMutableSet *v11; // x23
  unsigned __int8 v12; // w24
  NSMutableSet *v13; // x23
  NSMutableDictionary *v14; // x23
  NSMutableDictionary *v15; // x23

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v5);
  if ( v6
    || (v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests")),
        v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v4)),
        objc_release(v7),
        v6) )
  {
    if ( (unsigned int)objc_msgSend(v6, "remoteStreamId") != -1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v6, "remoteStreamId")));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator connectedHTTP1Streams](self, "connectedHTTP1Streams"));
      v10 = (unsigned int)-[NSMutableSet containsObject:](v9, "containsObject:", v8);
      objc_release(v9);
      if ( v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator sentHTTP1Requests](self, "sentHTTP1Requests"));
        v12 = (unsigned __int8)-[NSMutableSet containsObject:](v11, "containsObject:", v8);
        objc_release(v11);
        if ( (v12 & 1) == 0 )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator sentHTTP1Requests](self, "sentHTTP1Requests"));
          -[NSMutableSet addObject:](v13, "addObject:", v8);
          objc_release(v13);
          v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v6, v4);
          objc_release(v14);
          v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
          -[NSMutableDictionary removeObjectForKey:](v15, "removeObjectForKey:", v4);
          objc_release(v15);
          -[DLWHTTP2ProxyCoordinator sendPendingHTTP1Request:](self, "sendPendingHTTP1Request:", v6);
        }
      }
      objc_release(v8);
    }
  }
  objc_release(v6);
  objc_release(v4);
}
