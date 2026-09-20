// -[DLWHTTP2ProxyCoordinator connection:didConnectStreamId:] @ 0x1000f8748
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didConnectStreamId:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        int a4)
{
  __int64 v4; // x21
  NSMutableDictionary *remoteStreamIds; // x20
  NSNumber *v7; // x22
  void *v8; // x20
  NSMutableSet *v9; // x22
  NSNumber *v10; // x21

  v4 = *(_QWORD *)&a4;
  remoteStreamIds = self->_remoteStreamIds;
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", *(_QWORD *)&a4));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](remoteStreamIds, "objectForKeyedSubscript:", v7));
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator connectedHTTP1Streams](self, "connectedHTTP1Streams"));
    v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v4));
    -[NSMutableSet addObject:](v9, "addObject:", v10);
    objc_release(v10);
    objc_release(v9);
    -[DLWHTTP2ProxyCoordinator trySendPendingHTTP1RequestForClientStreamId:](
      self,
      "trySendPendingHTTP1RequestForClientStreamId:",
      v8);
  }
  objc_release(v8);
}
