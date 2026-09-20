// -[DLWProxyStream cleanupPreservingLocal:] @ 0x100191b3c
void __cdecl -[DLWProxyStream cleanupPreservingLocal:](DLWProxyStream *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  __CFHTTPMessage *messageRef; // x0
  GCDAsyncSocket *v6; // x21
  GCDAsyncUdpSocket *v7; // x21
  GCDAsyncUdpSocket *v8; // x21
  GCDAsyncUdpSocket *v9; // x21
  DLWHTTP2MitmSession *v10; // x21
  DLWHTTP2MitmSession *v11; // x21
  DLWHTTP2MitmSession *v12; // x21
  GCDAsyncSocket *v13; // x21
  GCDAsyncSocket *v14; // x21
  GCDAsyncSocket *v15; // x21
  NSMutableDictionary *v16; // x21
  NSMutableDictionary *v17; // x21
  _QWORD v18[5]; // [xsp+8h] [xbp-58h] BYREF
  objc_super v19; // [xsp+30h] [xbp-30h] BYREF

  v3 = a3;
  if ( !-[DLWProxyStream teardownComplete](self, "teardownComplete") || v3 )
  {
    messageRef = self->messageRef;
    if ( messageRef )
    {
      CFRelease(messageRef);
      self->messageRef = 0;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[DLWBaseStream teardown:](self, "teardown:", v6 != 0);
    objc_release(v6);
    -[DLWProxyStream closeLogHandle](self, "closeLogHandle");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream udpSocket](self, "udpSocket"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream udpSocket](self, "udpSocket"));
      -[GCDAsyncUdpSocket setDelegate:](v8, "setDelegate:", 0);
      objc_release(v8);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream udpSocket](self, "udpSocket"));
      -[GCDAsyncUdpSocket close](v9, "close");
      objc_release(v9);
      -[DLWProxyStream setUdpSocket:](self, "setUdpSocket:", 0);
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
    objc_release(v10);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
      -[DLWHTTP2MitmSession setDelegate:](v11, "setDelegate:", 0);
      objc_release(v11);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
      -[DLWHTTP2MitmSession close](v12, "close");
      objc_release(v12);
      -[DLWProxyStream setHttp2Session:](self, "setHttp2Session:", 0);
    }
    -[DLWProxyStream setPendingHTTP2ClientWriteCount:](self, "setPendingHTTP2ClientWriteCount:", 0);
    if ( !v3 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
      objc_release(v13);
      if ( v13 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
        -[GCDAsyncSocket setDelegate:](v14, "setDelegate:", 0);
        objc_release(v14);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
        -[GCDAsyncSocket disconnect](v15, "disconnect");
        objc_release(v15);
        -[DLWProxyStream setLocal:](self, "setLocal:", 0);
      }
    }
    v19.receiver = self;
    v19.super_class = (Class)&OBJC_CLASS___DLWProxyStream;
    -[DLWScriptStream cleanup](&v19, "cleanup");
    v16 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream relaySockets](self, "relaySockets"));
    objc_release(v16);
    if ( v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream relaySockets](self, "relaySockets"));
      v18[0] = _NSConcreteStackBlock;
      v18[1] = 3254779904LL;
      v18[2] = sub_100191DBC;
      v18[3] = &unk_10071D4D8;
      v18[4] = self;
      -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v17, "enumerateKeysAndObjectsUsingBlock:", v18);
      objc_release(v17);
      -[DLWProxyStream setRelaySockets:](self, "setRelaySockets:", 0);
    }
    -[DLWProxyStream setTeardownComplete:](self, "setTeardownComplete:", !v3);
  }
}
