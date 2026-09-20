// -[DLWHTTP2MitmSession sendResponseToClient:] @ 0x1000f4318 size=0x348
void __cdecl -[DLWHTTP2MitmSession sendResponseToClient:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x22
  NSNumber *v6; // x23
  void *v7; // x20
  void *v8; // x22
  DLWHTTP2FrameCodec *v9; // x23
  DLWHTTP2Frame *v10; // x23
  unsigned int v11; // w24
  void *v12; // x24
  void *v13; // x24
  DLWHTTP2FrameCodec *v14; // x24
  void *v15; // x23
  void *v16; // x23
  DLWHTTP2FrameCodec *v17; // x24
  DLWHTTP2MitmSessionDelegate *v18; // x0
  DLWHTTP2MitmSessionDelegate *v19; // x23
  NSMutableDictionary *v20; // x21
  NSNumber *v21; // x24

  v4 = objc_retain(a3);
  if ( !-[DLWHTTP2MitmSession isClosed](self, "isClosed") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "clientStreamId")));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
    objc_release(v6);
    objc_release(v5);
    if ( !v7 )
    {
LABEL_19:
      objc_release(v7);
      goto LABEL_20;
    }
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "toFrame"));
    if ( (unsigned int)objc_msgSend(v8, "hasFlag:", 1) )
      objc_msgSend(v7, "setEndStreamSentToClient:", 1);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
    -[DLWHTTP2FrameCodec sendFrame:](v9, "sendFrame:", v8);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
    if ( -[DLWHTTP2Frame length](v10, "length") )
    {
      v11 = (unsigned int)objc_msgSend(v4, "endStream");
      objc_release(v10);
      if ( !v11 )
      {
LABEL_11:
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "trailerFrame"));
        objc_release(v15);
        if ( v15 )
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "trailerFrame"));
          objc_msgSend(v7, "setTrailerFrame:", 0);
          objc_msgSend(v7, "setEndStreamSentToClient:", 1);
          v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
          -[DLWHTTP2FrameCodec sendFrame:](v17, "sendFrame:", v16);
          objc_release(v17);
          objc_release(v16);
        }
        v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession delegate](self, "delegate"));
        v19 = v18;
        if ( v18 && (objc_opt_respondsToSelector(v18, "mitmSession:didReceiveResponse:forStreamId:") & 1) != 0 )
          -[DLWHTTP2MitmSessionDelegate mitmSession:didReceiveResponse:forStreamId:](
            v19,
            "mitmSession:didReceiveResponse:forStreamId:",
            self,
            v4,
            objc_msgSend(v4, "clientStreamId"));
        objc_msgSend(v7, "setBufferingResponseFrames:", 0);
        objc_msgSend(v7, "setAwaitingResponseSend:", 0);
        if ( (unsigned int)objc_msgSend(v7, "endStreamSentToClient") )
        {
          objc_msgSend(v7, "setResponse:", 0);
          v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
          v21 = objc_retainAutoreleasedReturnValue(
                  +[NSNumber numberWithInt:](
                    &OBJC_CLASS___NSNumber,
                    "numberWithInt:",
                    objc_msgSend(v4, "clientStreamId")));
          -[NSMutableDictionary removeObjectForKey:](v20, "removeObjectForKey:", v21);
          objc_release(v21);
          objc_release(v20);
        }
        objc_release(v19);
        objc_release(v8);
        goto LABEL_19;
      }
      v10 = objc_retainAutoreleasedReturnValue(
              +[DLWHTTP2Frame frameWithType:streamId:](
                &OBJC_CLASS___DLWHTTP2Frame,
                "frameWithType:streamId:",
                0,
                objc_msgSend(v4, "clientStreamId")));
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
      -[DLWHTTP2Frame setData:](v10, "setData:", v12);
      objc_release(v12);
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "trailerFrame"));
      objc_release(v13);
      if ( !v13 )
      {
        -[DLWHTTP2Frame setFlag:](v10, "setFlag:", 1);
        objc_msgSend(v7, "setEndStreamSentToClient:", 1);
      }
      v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
      -[DLWHTTP2FrameCodec sendFrame:](v14, "sendFrame:", v10);
      objc_release(v14);
    }
    objc_release(v10);
    goto LABEL_11;
  }
LABEL_20:
  objc_release(v4);
}