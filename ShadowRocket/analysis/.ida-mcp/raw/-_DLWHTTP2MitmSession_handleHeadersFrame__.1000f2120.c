// -[DLWHTTP2MitmSession handleHeadersFrame:] @ 0x1000f2120 size=0x2b4
void __cdecl -[DLWHTTP2MitmSession handleHeadersFrame:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2ProxyRequest *v5; // x0
  DLWHTTP2ProxyRequest *v6; // x20
  NSString *v7; // x21
  NSString *v8; // x0
  NSString *v9; // x22
  __int64 v10; // x1
  void *v11; // x24
  void *v12; // x25
  NSMutableDictionary *v13; // x25
  NSNumber *v14; // x26
  DLWHTTP2ScriptHandler *v15; // x25
  DLWHTTP2MitmSession *v16; // x23
  unsigned int v17; // w25
  DLWHTTP2ScriptHandler *v18; // x26
  DLWHTTP2MitmSession *v19; // x23
  _QWORD v20[4]; // [xsp+0h] [xbp-70h] BYREF
  id v21; // [xsp+20h] [xbp-50h]
  unsigned int v22; // [xsp+28h] [xbp-48h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWHTTP2ProxyRequest requestWithFrame:](&OBJC_CLASS___DLWHTTP2ProxyRequest, "requestWithFrame:", v4));
  v6 = v5;
  if ( v5 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest authority](v5, "authority"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession targetHost](self, "targetHost"));
    if ( v8 )
    {
      objc_release(v8);
    }
    else if ( -[NSString length](v7, "length") )
    {
      -[DLWHTTP2MitmSession setTargetHost:](self, "setTargetHost:", v7);
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest fullURL](v6, "fullURL"));
    v11 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTP2StreamContext, v10);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "uuid"));
    -[DLWHTTP2ProxyMessage setUuid:](v6, "setUuid:", v12);
    objc_release(v12);
    objc_msgSend(v11, "setRequest:", v6);
    objc_msgSend(v11, "setUrl:", v9);
    objc_msgSend(v11, "setRequestEndStream:", objc_msgSend(v4, "hasFlag:", 1));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithInt:](
              &OBJC_CLASS___NSNumber,
              "numberWithInt:",
              -[DLWHTTP2ProxyMessage clientStreamId](v6, "clientStreamId")));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v13, "setObject:forKeyedSubscript:", v11, v14);
    objc_release(v14);
    objc_release(v13);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](self, "scriptHandler"));
    objc_release(v15);
    if ( v15 )
    {
      v16 = objc_retain(self);
      v17 = -[DLWHTTP2ProxyMessage clientStreamId](v6, "clientStreamId");
      v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](v16, "scriptHandler"));
      v20[0] = _NSConcreteStackBlock;
      v20[1] = 3254779904LL;
      v20[2] = sub_1000F23D4;
      v20[3] = &unk_10071B7B0;
      v21 = v16;
      v22 = v17;
      v19 = objc_retain(v16);
      -[DLWHTTP2ScriptHandler asyncMatchRuleForRequest:completion:](
        v18,
        "asyncMatchRuleForRequest:completion:",
        v6,
        v20);
      objc_release(v18);
      objc_release(v21);
      objc_release(v19);
    }
    else
    {
      objc_msgSend(v11, "setRuleResolved:", 1);
      if ( !-[DLWHTTP2MitmSession isUpstreamConnected](self, "isUpstreamConnected")
        && !-[DLWHTTP2MitmSession isUpstreamConnecting](self, "isUpstreamConnecting") )
      {
        -[DLWHTTP2MitmSession connectToUpstreamForRequest:](self, "connectToUpstreamForRequest:", v6);
      }
      if ( (unsigned int)objc_msgSend(v11, "requestEndStream")
        && ((unsigned int)objc_msgSend(v11, "requestForwarded") & 1) == 0 )
      {
        -[DLWHTTP2MitmSession forwardResolvedContext:](self, "forwardResolvedContext:", v11);
      }
    }
    objc_release(v11);
    objc_release(v9);
    objc_release(v7);
  }
  objc_release(v6);
  objc_release(v4);
}