// -[DLWHTTP2MitmSession coordinator:sendFrame:toClient:] @ 0x1000f4660 size=0x474
void __cdecl -[DLWHTTP2MitmSession coordinator:sendFrame:toClient:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL4 v5; // w20
  id v7; // x19
  NSMutableDictionary *v8; // x22
  NSNumber *v9; // x23
  void *v10; // x20
  void *v11; // x22
  void *v12; // x23
  void *v13; // x22
  void *v14; // x23
  unsigned int v15; // w22
  void *v16; // x22
  void *v17; // x23
  void *v18; // x24
  void *v19; // x22
  DLWHTTP2ScriptHandler *v20; // x22
  void *v21; // x23
  void *v22; // x24
  DLWHTTP2FrameCodec *v23; // x21
  DLWHTTP2FrameCodec *v24; // x0
  DLWHTTP2FrameCodec *v25; // x22
  void *v26; // x23
  void *v27; // x24
  void *v28; // x25
  void *v29; // x26
  void *v30; // x27
  void *v31; // x22
  void *v32; // x23
  void *v33; // x24
  void *v34; // x22
  void *v35; // x22

  v5 = a5;
  v7 = objc_retain(a4);
  if ( v5 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v7, "streamId")));
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v9));
    objc_release(v9);
    objc_release(v8);
    if ( !v10 || ((unsigned int)objc_msgSend(v10, "endStreamSentToClient") & 1) != 0 )
      goto LABEL_25;
    if ( -[DLWHTTP2MitmSession shouldBufferResponseFramesForContext:](
           self,
           "shouldBufferResponseFramesForContext:",
           v10) )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "data"));
      v12 = objc_msgSend(v11, "length");
      objc_release(v11);
      if ( v12 )
      {
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "responseBody"));
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "data"));
        objc_msgSend(v13, "appendData:", v14);
        objc_release(v14);
        objc_release(v13);
      }
      v15 = (unsigned int)objc_msgSend(v7, "hasFlag:", 1);
      if ( (unsigned int)objc_msgSend(v7, "isTrailer") )
        objc_msgSend(v10, "setTrailerFrame:", v7);
      if ( v15 )
      {
        objc_msgSend(v10, "setBufferingResponseFrames:", 0);
        objc_msgSend(v10, "setResponseEndStream:", 1);
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "responseBody"));
        v17 = objc_msgSend(v16, "copy");
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "response"));
        objc_msgSend(v18, "setBody:", v17);
        objc_release(v18);
        objc_release(v17);
        objc_release(v16);
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "response"));
        objc_msgSend(v19, "setEndStream:", 1);
        objc_release(v19);
        if ( (unsigned int)objc_msgSend(v10, "needsResponseRewrite") )
        {
          v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](self, "scriptHandler"));
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "response"));
          v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "rewriteSet"));
          -[DLWHTTP2ScriptHandler executeRewriteForResponse:withRewriteSet:](
            v20,
            "executeRewriteForResponse:withRewriteSet:",
            v21,
            v22);
          objc_release(v22);
          objc_release(v21);
          objc_release(v20);
        }
        if ( (unsigned int)objc_msgSend(v10, "needsResponseScript") )
        {
          -[DLWHTTP2MitmSession executeResponseScriptForContext:](self, "executeResponseScriptForContext:", v10);
LABEL_25:
          objc_release(v10);
          goto LABEL_26;
        }
        v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "response"));
        -[DLWHTTP2MitmSession sendResponseToClient:](self, "sendResponseToClient:", v25);
      }
      else
      {
        if ( !(unsigned int)objc_msgSend(v10, "needsResponseScript") )
          goto LABEL_25;
        v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "responseScript"));
        if ( ((unsigned int)-[DLWHTTP2FrameCodec requiresBody](v25, "requiresBody") & 1) != 0 )
        {
          v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "responseScript"));
          if ( objc_msgSend(v26, "maxSize") )
          {
            v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "responseBody"));
            v28 = objc_msgSend(v27, "length");
            v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "responseScript"));
            v30 = objc_msgSend(v29, "maxSize");
            objc_release(v29);
            objc_release(v27);
            objc_release(v26);
            objc_release(v25);
            if ( v28 > v30 )
            {
              objc_msgSend(v10, "setBufferingResponseFrames:", 0);
              v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "responseBody"));
              v32 = objc_msgSend(v31, "copy");
              v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "response"));
              objc_msgSend(v33, "setBody:", v32);
              objc_release(v33);
              objc_release(v32);
              objc_release(v31);
              v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "response"));
              objc_msgSend(v34, "setEndStream:", 0);
              objc_release(v34);
              objc_msgSend(v10, "setNeedsResponseScript:", 0);
              objc_msgSend(v10, "setNeedsResponseRewrite:", 0);
              v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "response"));
              -[DLWHTTP2MitmSession sendResponseToClient:](self, "sendResponseToClient:", v35);
              objc_release(v35);
              objc_msgSend(v10, "setResponse:", 0);
            }
            goto LABEL_25;
          }
          objc_release(v26);
        }
      }
      v24 = v25;
    }
    else
    {
      if ( (unsigned int)objc_msgSend(v7, "hasFlag:", 1) )
        objc_msgSend(v10, "setEndStreamSentToClient:", 1);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
      -[DLWHTTP2FrameCodec sendFrame:](v23, "sendFrame:", v7);
      v24 = v23;
    }
    objc_release(v24);
    goto LABEL_25;
  }
LABEL_26:
  objc_release(v7);
}