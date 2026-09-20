// -[DLWHTTP2MitmSession close] @ 0x1000f0de0 size=0x100
void __cdecl -[DLWHTTP2MitmSession close](DLWHTTP2MitmSession *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSMutableDictionary *v4; // x20
  NSMutableDictionary *v5; // x20
  DLWHTTP2ScriptHandler *scriptHandler; // x0
  DLWHTTP2FrameCodec *codec; // x0
  DLWHTTP2FrameCodec *v8; // x0
  DLWHTTP2ProxyCoordinator *coordinator; // x0
  DLWHTTP2ProxyCoordinator *v10; // x0

  if ( (void *)-[DLWHTTP2MitmSession state](self, "state") != (void *)2 )
  {
    -[DLWHTTP2MitmSession setState:](self, "setState:", 2);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
    -[NSMutableData setLength:](v3, "setLength:", 0);
    objc_release(v3);
    -[DLWHTTP2MitmSession setClientWriteBlocked:](self, "setClientWriteBlocked:", 0);
    -[DLWHTTP2MitmSession setUpstreamReadSuspended:](self, "setUpstreamReadSuspended:", 0);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v4, "enumerateKeysAndObjectsUsingBlock:", &stru_10071B790);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
    objc_release(v5);
    scriptHandler = self->_scriptHandler;
    self->_scriptHandler = 0;
    objc_release(scriptHandler);
    codec = self->_codec;
    if ( codec )
    {
      -[DLWHTTP2FrameCodec setDelegate:](codec, "setDelegate:", 0);
      v8 = self->_codec;
      self->_codec = 0;
      objc_release(v8);
    }
    coordinator = self->_coordinator;
    if ( coordinator )
    {
      -[DLWHTTP2ProxyCoordinator disconnect](coordinator, "disconnect");
      v10 = self->_coordinator;
      self->_coordinator = 0;
      objc_release(v10);
    }
  }
}