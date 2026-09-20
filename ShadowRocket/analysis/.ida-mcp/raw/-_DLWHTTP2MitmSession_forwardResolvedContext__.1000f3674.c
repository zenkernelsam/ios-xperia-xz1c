// -[DLWHTTP2MitmSession forwardResolvedContext:] @ 0x1000f3674 size=0x288
void __cdecl -[DLWHTTP2MitmSession forwardResolvedContext:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 v5; // w0
  void *v6; // x20
  void *v7; // x22
  id v8; // x20
  void *v9; // x22
  void *v10; // x23
  DLWHTTP2ScriptHandler *v11; // x22
  void *v12; // x23
  void *v13; // x24
  unsigned __int8 v14; // w25
  DLWHTTP2ProxyCoordinator *v15; // x22
  void *v16; // x23
  void *v17; // x22
  NSMutableDictionary *v18; // x21
  void *v19; // x23
  NSNumber *v20; // x22

  v4 = objc_retain(a3);
  v5 = -[DLWHTTP2MitmSession isClosed](self, "isClosed");
  if ( v4 )
  {
    if ( (v5 & 1) == 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
      objc_release(v6);
      if ( v6 )
      {
        v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
        v8 = objc_retainAutoreleasedReturnValue(
               -[DLWHTTP2MitmSession contextForActiveStreamId:](
                 self,
                 "contextForActiveStreamId:",
                 objc_msgSend(v7, "clientStreamId")));
        objc_release(v7);
        if ( v8 == v4 )
        {
          objc_msgSend(v4, "setRequestForwarded:", 1);
          v9 = objc_msgSend(v4, "requestEndStream");
          v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
          objc_msgSend(v10, "setEndStream:", v9);
          objc_release(v10);
          if ( !(unsigned int)objc_msgSend(v4, "needsRequestRewrite") )
            goto LABEL_15;
          v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](self, "scriptHandler"));
          v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "rewriteSet"));
          v14 = -[DLWHTTP2ScriptHandler executeRewriteForRequest:withRewriteSet:](
                  v11,
                  "executeRewriteForRequest:withRewriteSet:",
                  v12,
                  v13);
          objc_release(v13);
          objc_release(v12);
          objc_release(v11);
          objc_msgSend(v4, "setNeedsRequestRewrite:", 0);
          if ( (v14 & 1) == 0 )
          {
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
            -[DLWHTTP2MitmSession sendRejectResponseForStreamId:statusCode:](
              self,
              "sendRejectResponseForStreamId:statusCode:",
              objc_msgSend(v17, "clientStreamId"),
              200);
            objc_release(v17);
            v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
            v20 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithInt:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithInt:",
                      objc_msgSend(v19, "clientStreamId")));
            -[NSMutableDictionary removeObjectForKey:](v18, "removeObjectForKey:", v20);
            objc_release(v20);
            objc_release(v19);
            objc_release(v18);
          }
          else
          {
LABEL_15:
            if ( (unsigned int)objc_msgSend(v4, "needsRequestScript") )
            {
              -[DLWHTTP2MitmSession processRequestScriptForContext:](self, "processRequestScriptForContext:", v4);
            }
            else
            {
              v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
              v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
              -[DLWHTTP2ProxyCoordinator forwardRequest:](v15, "forwardRequest:", v16);
              objc_release(v16);
              objc_release(v15);
              -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData");
            }
          }
        }
        objc_release(v8);
      }
    }
  }
  objc_release(v4);
}