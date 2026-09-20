// -[DLWScriptStream startScriptResponseStream] @ 0x100117f6c
void __cdecl -[DLWScriptStream startScriptResponseStream](DLWScriptStream *self, SEL a2)
{
  DLWHTTPMessage *responseMessage; // x0
  NSString *url; // x20
  DLWURLChangeDetector *v5; // x21
  DLWRuleManager *v6; // x20
  NSString *v7; // x21
  DLWHTTPRewriteSet *v8; // x0
  DLWHTTPRewriteSet *httpRewriteSet; // x8
  DLWHTTPRewriteSet *v10; // x0
  DLWRuleManager *v11; // x20
  NSString *v12; // x21
  DLWScriptItem *v13; // x0
  DLWScriptItem *responseScript; // x8
  DLWHTTPMessage *v15; // x0
  DLWHTTPMessage *v16; // x8
  DLWLogger *v17; // x20
  NSNumber *v18; // x21
  NSString *v19; // x19
  id v20; // x20

  responseMessage = self->_responseMessage;
  self->_responseMessage = 0;
  objc_release(responseMessage);
  url = self->_url;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream urlDetector](self, "urlDetector"));
  -[DLWURLChangeDetector setUrl:](v5, "setUrl:", url);
  objc_release(v5);
  if ( -[DLWURLChangeDetector isRewriteEnabled](self->_urlDetector, "isRewriteEnabled") )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    v8 = (DLWHTTPRewriteSet *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpRewriteWithURLString:](v6, "httpRewriteWithURLString:", v7));
    httpRewriteSet = self->_httpRewriteSet;
    self->_httpRewriteSet = v8;
    objc_release(httpRewriteSet);
    objc_release(v7);
    objc_release(v6);
  }
  else
  {
    v10 = self->_httpRewriteSet;
    if ( v10 )
      -[DLWHTTPRewriteSet reset](v10, "reset");
  }
  if ( -[DLWURLChangeDetector isResponseEnabled](self->_urlDetector, "isResponseEnabled") )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    v13 = (DLWScriptItem *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager responseScriptWithURLString:](v11, "responseScriptWithURLString:", v12));
    responseScript = self->_responseScript;
    self->_responseScript = v13;
    objc_release(responseScript);
    objc_release(v12);
    objc_release(v11);
    self->_responseLength = 0;
    if ( self->_responseScript || -[DLWHTTPRewriteSet isResponseEnabled](self->_httpRewriteSet, "isResponseEnabled") )
    {
      v15 = -[DLWHTTPMessage initEmptyWithIsRequest:](
              objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
              "initEmptyWithIsRequest:",
              0);
      v16 = self->_responseMessage;
      self->_responseMessage = v15;
      objc_release(v16);
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        -[DLWLogger log:format:](
          v17,
          "log:format:",
          3,
          CFSTR("stream <%@> proxy response script match => %@"),
          v18,
          v19);
        objc_release(v19);
        objc_release(v18);
        objc_release(v17);
      }
    }
  }
  else if ( !self->_allowScripting && -[DLWHTTPRewriteSet isResponseEnabled](self->_httpRewriteSet, "isResponseEnabled") )
  {
    v20 = -[DLWHTTPMessage initEmptyWithIsRequest:](
            objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
            "initEmptyWithIsRequest:",
            0);
    -[DLWScriptStream setResponseMessage:](self, "setResponseMessage:", v20);
    objc_release(v20);
  }
}
