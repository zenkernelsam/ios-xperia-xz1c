// -[DLWHTTP2ProxyCoordinator forwardHTTP2Request:] @ 0x1000f72d0
void __cdecl -[DLWHTTP2ProxyCoordinator forwardHTTP2Request:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  DLWHTTP2UpstreamConnection *v6; // x22
  void *v7; // x0
  void *v8; // x22
  NSNumber *v9; // x23
  NSMutableDictionary *remoteStreamIds; // x21
  NSNumber *v11; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "toFrame"));
  objc_msgSend(v5, "setStreamId:", 0xFFFFFFFFLL);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
  -[DLWHTTP2UpstreamConnection writeFrame:](v6, "writeFrame:", v5);
  objc_release(v6);
  v7 = objc_msgSend(v5, "streamId");
  if ( (_DWORD)v7 != -1 )
  {
    v8 = v7;
    objc_msgSend(v4, "setRemoteStreamId:", v7);
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "clientStreamId")));
    remoteStreamIds = self->_remoteStreamIds;
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v8));
    -[NSMutableDictionary setObject:forKeyedSubscript:](remoteStreamIds, "setObject:forKeyedSubscript:", v9, v11);
    objc_release(v11);
    objc_release(v9);
  }
  objc_release(v5);
  objc_release(v4);
}
