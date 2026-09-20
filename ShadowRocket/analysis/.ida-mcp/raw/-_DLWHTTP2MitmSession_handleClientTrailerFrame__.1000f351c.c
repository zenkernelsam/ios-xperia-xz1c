// -[DLWHTTP2MitmSession handleClientTrailerFrame:] @ 0x1000f351c size=0x158
void __cdecl -[DLWHTTP2MitmSession handleClientTrailerFrame:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  void *v4; // x21
  NSMutableDictionary *v5; // x22
  NSNumber *v6; // x23
  void *v7; // x19
  DLWHTTP2ProxyCoordinator *v8; // x20
  NSData *v9; // x22
  void *v10; // x21

  v4 = objc_msgSend(a3, "streamId");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v4));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
  {
    objc_msgSend(v7, "setRequestEndStream:", 1);
    if ( (unsigned int)objc_msgSend(v7, "ruleResolved") && ((unsigned int)objc_msgSend(v7, "requestForwarded") & 1) == 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "request"));
      objc_msgSend(v10, "setEndStream:", 1);
      objc_release(v10);
      -[DLWHTTP2MitmSession forwardResolvedContext:](self, "forwardResolvedContext:", v7);
    }
    else if ( (unsigned int)objc_msgSend(v7, "requestForwarded") )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
      v9 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
      -[DLWHTTP2ProxyCoordinator forwardData:forStreamId:endStream:](
        v8,
        "forwardData:forStreamId:endStream:",
        v9,
        v4,
        1);
      objc_release(v9);
      objc_release(v8);
    }
  }
  else
  {
    -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData");
  }
  objc_release(v7);
}