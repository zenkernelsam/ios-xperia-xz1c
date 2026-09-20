// -[DLWHTTP2ProxyCoordinator forwardData:forStreamId:endStream:] @ 0x1000f77ac
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2ProxyCoordinator forwardData:forStreamId:endStream:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        int a4,
        bool a5)
{
  _BOOL4 v5; // w22
  __int64 v6; // x23
  id v8; // x19
  NSMutableDictionary *v9; // x24
  NSNumber *v10; // x25
  void *v11; // x20
  DLWHTTP2UpstreamConnection *v12; // x24
  void *v13; // x25
  DLWHTTP2Frame *v14; // x23
  DLWHTTP2UpstreamConnection *v15; // x21
  NSMutableDictionary *v16; // x24
  NSNumber *v17; // x25
  void *v18; // x24
  void *v19; // x25
  void *v20; // x24
  void *v21; // x25
  void *v22; // x24

  v5 = a5;
  v6 = *(_QWORD *)&a4;
  v8 = objc_retain(a3);
  if ( self->_upstreamConnection )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
    v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
    v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", v10));
    objc_release(v10);
    objc_release(v9);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
    v13 = -[DLWHTTP2UpstreamConnection protocolType](v12, "protocolType");
    objc_release(v12);
    if ( v13 == (void *)1 )
    {
      if ( !v11 || (unsigned int)objc_msgSend(v11, "remoteStreamId") == -1 )
        goto LABEL_12;
      v14 = objc_retainAutoreleasedReturnValue(
              +[DLWHTTP2Frame frameWithType:streamId:](
                &OBJC_CLASS___DLWHTTP2Frame,
                "frameWithType:streamId:",
                0,
                objc_msgSend(v11, "remoteStreamId")));
      -[DLWHTTP2Frame setData:](v14, "setData:", v8);
      -[DLWHTTP2Frame setFlags:](v14, "setFlags:", 0);
      if ( !v5 )
        goto LABEL_10;
      goto LABEL_9;
    }
    if ( v11 )
    {
      v14 = objc_retainAutoreleasedReturnValue(
              +[DLWHTTP2Frame frameWithType:streamId:](
                &OBJC_CLASS___DLWHTTP2Frame,
                "frameWithType:streamId:",
                0,
                objc_msgSend(v11, "remoteStreamId")));
      -[DLWHTTP2Frame setData:](v14, "setData:", v8);
      if ( !v5 )
      {
LABEL_10:
        v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
        -[DLWHTTP2UpstreamConnection writeFrame:](v15, "writeFrame:", v14);
        objc_release(v15);
LABEL_11:
        objc_release(v14);
LABEL_12:
        objc_release(v11);
        goto LABEL_13;
      }
LABEL_9:
      -[DLWHTTP2Frame setFlag:](v14, "setFlag:", 1);
      goto LABEL_10;
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
    v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
    v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", v17));
    objc_release(v17);
    objc_release(v16);
    if ( !v11 )
      goto LABEL_12;
    if ( objc_msgSend(v8, "length") )
    {
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "body"));
      v19 = objc_msgSend(v18, "length");
      objc_release(v18);
      if ( !v19 )
      {
        objc_msgSend(v11, "setBody:", v8);
        if ( !v5 )
          goto LABEL_20;
        goto LABEL_19;
      }
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "body"));
      v21 = objc_msgSend(v20, "mutableCopy");
      objc_release(v20);
      objc_msgSend(v21, "appendData:", v8);
      v22 = objc_msgSend(v21, "copy");
      objc_msgSend(v11, "setBody:", v22);
      objc_release(v22);
      objc_release(v21);
    }
    if ( !v5 )
    {
LABEL_20:
      v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
      -[DLWHTTP2ProxyCoordinator trySendPendingHTTP1RequestForClientStreamId:](
        self,
        "trySendPendingHTTP1RequestForClientStreamId:",
        v14);
      goto LABEL_11;
    }
LABEL_19:
    objc_msgSend(v11, "setEndStream:", 1);
    goto LABEL_20;
  }
LABEL_13:
  objc_release(v8);
}
