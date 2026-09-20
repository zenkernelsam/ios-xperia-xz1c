// -[DLWHTTP2ProxyCoordinator forwardRequest:] @ 0x1000f7184
void __cdecl -[DLWHTTP2ProxyCoordinator forwardRequest:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2UpstreamConnection *v5; // x21
  void *v6; // x22
  NSMutableDictionary *v7; // x21
  NSNumber *v8; // x22
  NSMutableDictionary *v9; // x20
  NSNumber *v10; // x21

  v4 = objc_retain(a3);
  if ( self->_upstreamConnection )
  {
    if ( -[DLWHTTP2ProxyCoordinator isConnected](self, "isConnected") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
      v6 = -[DLWHTTP2UpstreamConnection protocolType](v5, "protocolType");
      objc_release(v5);
      if ( v6 == (void *)1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
        v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "clientStreamId")));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v7, "setObject:forKeyedSubscript:", v4, v8);
        objc_release(v8);
        objc_release(v7);
        -[DLWHTTP2ProxyCoordinator forwardHTTP2Request:](self, "forwardHTTP2Request:", v4);
      }
      else
      {
        -[DLWHTTP2ProxyCoordinator forwardHTTP1Request:](self, "forwardHTTP1Request:", v4);
      }
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
      v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "clientStreamId")));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v9, "setObject:forKeyedSubscript:", v4, v10);
      objc_release(v10);
      objc_release(v9);
    }
  }
  objc_release(v4);
}
