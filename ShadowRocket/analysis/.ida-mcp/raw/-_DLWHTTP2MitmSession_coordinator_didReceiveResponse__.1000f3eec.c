// -[DLWHTTP2MitmSession coordinator:didReceiveResponse:] @ 0x1000f3eec size=0x224
void __cdecl -[DLWHTTP2MitmSession coordinator:didReceiveResponse:](DLWHTTP2MitmSession *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  NSMutableDictionary *v6; // x22
  NSNumber *v7; // x23
  void *v8; // x20
  void *v9; // x22
  void *v10; // x22
  unsigned __int8 v11; // w23
  DLWHTTP2ScriptHandler *v12; // x22
  void *v13; // x23
  void *v14; // x22
  unsigned __int8 v15; // w23

  v5 = objc_retain(a4);
  if ( !-[DLWHTTP2MitmSession isClosed](self, "isClosed") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v5, "clientStreamId")));
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v7));
    objc_release(v7);
    objc_release(v6);
    if ( !v8 )
    {
LABEL_19:
      objc_release(v8);
      goto LABEL_20;
    }
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "uuid"));
    objc_msgSend(v5, "setUuid:", v9);
    objc_release(v9);
    if ( ((unsigned int)objc_msgSend(v8, "needsResponseRewrite") & 1) != 0
      || (unsigned int)objc_msgSend(v8, "needsResponseScript") )
    {
      objc_msgSend(v8, "setResponse:", v5);
    }
    if ( (unsigned int)objc_msgSend(v8, "needsResponseRewrite") )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "rewriteSet"));
      if ( (unsigned int)objc_msgSend(v10, "isResponseBodyRequired") )
      {
        v11 = (unsigned __int8)objc_msgSend(v5, "endStream");
        objc_release(v10);
        if ( (v11 & 1) == 0 )
          goto LABEL_15;
      }
      else
      {
        objc_release(v10);
      }
      v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](self, "scriptHandler"));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "rewriteSet"));
      -[DLWHTTP2ScriptHandler executeRewriteForResponse:withRewriteSet:](
        v12,
        "executeRewriteForResponse:withRewriteSet:",
        v5,
        v13);
      objc_release(v13);
      objc_release(v12);
    }
    if ( !(unsigned int)objc_msgSend(v8, "needsResponseScript") )
    {
      -[DLWHTTP2MitmSession sendResponseToClient:](self, "sendResponseToClient:", v5);
      goto LABEL_19;
    }
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "responseScript"));
    if ( (unsigned int)objc_msgSend(v14, "requiresBody") )
    {
      v15 = (unsigned __int8)objc_msgSend(v5, "endStream");
      objc_release(v14);
      if ( (v15 & 1) == 0 )
      {
LABEL_15:
        objc_msgSend(v8, "setBufferingResponseFrames:", 1);
        objc_msgSend(v8, "setAwaitingResponseSend:", 1);
        objc_msgSend(v8, "setResponseEndStream:", 0);
        goto LABEL_19;
      }
    }
    else
    {
      objc_release(v14);
    }
    -[DLWHTTP2MitmSession executeResponseScriptForContext:](self, "executeResponseScriptForContext:", v8);
    goto LABEL_19;
  }
LABEL_20:
  objc_release(v5);
}