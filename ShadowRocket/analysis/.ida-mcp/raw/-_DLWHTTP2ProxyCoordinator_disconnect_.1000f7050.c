// -[DLWHTTP2ProxyCoordinator disconnect] @ 0x1000f7050
void __cdecl -[DLWHTTP2ProxyCoordinator disconnect](DLWHTTP2ProxyCoordinator *self, SEL a2)
{
  DLWHTTP2UpstreamConnection *upstreamConnection; // x0
  DLWHTTP2UpstreamConnection *v4; // x0
  NSMutableDictionary *v5; // x20
  NSMutableDictionary *v6; // x20
  NSMutableDictionary *v7; // x20
  NSMutableDictionary *v8; // x20
  NSMutableSet *v9; // x20
  NSMutableSet *v10; // x20

  upstreamConnection = self->_upstreamConnection;
  if ( upstreamConnection )
  {
    -[DLWHTTP2UpstreamConnection setDelegate:](upstreamConnection, "setDelegate:", 0);
    -[DLWHTTP2UpstreamConnection disconnect](self->_upstreamConnection, "disconnect");
    v4 = self->_upstreamConnection;
    self->_upstreamConnection = 0;
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator remoteStreamIds](self, "remoteStreamIds"));
    -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
    -[NSMutableDictionary removeAllObjects](v6, "removeAllObjects");
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
    -[NSMutableDictionary removeAllObjects](v7, "removeAllObjects");
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeResponses](self, "activeResponses"));
    -[NSMutableDictionary removeAllObjects](v8, "removeAllObjects");
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator connectedHTTP1Streams](self, "connectedHTTP1Streams"));
    -[NSMutableSet removeAllObjects](v9, "removeAllObjects");
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator sentHTTP1Requests](self, "sentHTTP1Requests"));
    -[NSMutableSet removeAllObjects](v10, "removeAllObjects");
    objc_release(v10);
    -[DLWHTTP2ProxyCoordinator setIsConnected:](self, "setIsConnected:", 0);
  }
}
