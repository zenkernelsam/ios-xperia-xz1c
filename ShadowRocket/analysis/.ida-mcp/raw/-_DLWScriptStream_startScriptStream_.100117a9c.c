// -[DLWScriptStream startScriptStream] @ 0x100117a9c
void __cdecl -[DLWScriptStream startScriptStream](DLWScriptStream *self, SEL a2)
{
  DLWHTTPMessage *requestMessage; // x0
  DLWHTTPMessage *responseMessage; // x0
  NSString *url; // x20
  DLWURLChangeDetector *v6; // x21
  DLWRuleManager *v7; // x20
  NSString *v8; // x21
  DLWHTTPRewriteSet *v9; // x0
  DLWHTTPRewriteSet *httpRewriteSet; // x8
  DLWHTTPRewriteSet *v11; // x0
  DLWScriptItem *requestScript; // x0
  DLWRuleManager *v13; // x20
  NSString *v14; // x21
  DLWScriptItem *v15; // x0
  DLWScriptItem *v16; // x8
  DLWHTTPMessage *v17; // x0
  DLWHTTPMessage *v18; // x8
  DLWLogger *v19; // x20
  NSNumber *v20; // x21
  NSString *v21; // x22
  DLWScriptItem *responseScript; // x0
  DLWRuleManager *v23; // x20
  NSString *v24; // x21
  DLWScriptItem *v25; // x0
  DLWScriptItem *v26; // x8
  DLWHTTPMessage *v27; // x0
  DLWHTTPMessage *v28; // x8
  DLWLogger *v29; // x20
  NSNumber *v30; // x21
  NSString *v31; // x22
  DLWScriptItem *v32; // x0
  DLWScriptItem *v33; // x0
  DLWHTTPRewriteSet *v34; // x0
  DLWLogger *v35; // x20
  NSNumber *v36; // x21
  NSString *v37; // x19

  requestMessage = self->_requestMessage;
  self->_requestMessage = 0;
  objc_release(requestMessage);
  responseMessage = self->_responseMessage;
  self->_responseMessage = 0;
  objc_release(responseMessage);
  url = self->_url;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream urlDetector](self, "urlDetector"));
  -[DLWURLChangeDetector setUrl:](v6, "setUrl:", url);
  objc_release(v6);
  if ( -[DLWURLChangeDetector isRewriteEnabled](self->_urlDetector, "isRewriteEnabled") )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    v9 = (DLWHTTPRewriteSet *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpRewriteWithURLString:](v7, "httpRewriteWithURLString:", v8));
    httpRewriteSet = self->_httpRewriteSet;
    self->_httpRewriteSet = v9;
    objc_release(httpRewriteSet);
    objc_release(v8);
    objc_release(v7);
  }
  else
  {
    v11 = self->_httpRewriteSet;
    if ( v11 )
      -[DLWHTTPRewriteSet reset](v11, "reset");
  }
  if ( self->_allowScripting || -[DLWHTTPRewriteSet count](self->_httpRewriteSet, "count") )
  {
    if ( -[DLWURLChangeDetector isRequestEnabled](self->_urlDetector, "isRequestEnabled") )
    {
      self->_requestLength = 0;
      requestScript = self->_requestScript;
      self->_requestScript = 0;
      objc_release(requestScript);
      if ( self->_allowScripting )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        v15 = (DLWScriptItem *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager requestScriptWithURLString:](v13, "requestScriptWithURLString:", v14));
        v16 = self->_requestScript;
        self->_requestScript = v15;
        objc_release(v16);
        objc_release(v14);
        objc_release(v13);
      }
      if ( -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
      {
        v17 = -[DLWHTTPMessage initEmptyWithIsRequest:](
                objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
                "initEmptyWithIsRequest:",
                1);
        v18 = self->_requestMessage;
        self->_requestMessage = v17;
        objc_release(v18);
        if ( byte_100804E10 == 1 )
        {
          v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
          -[DLWLogger log:format:](
            v19,
            "log:format:",
            3,
            CFSTR("stream <%@> proxy request script match => %@"),
            v20,
            v21);
          objc_release(v21);
          objc_release(v20);
          objc_release(v19);
        }
      }
    }
    if ( -[DLWURLChangeDetector isResponseEnabled](self->_urlDetector, "isResponseEnabled") )
    {
      self->_responseLength = 0;
      responseScript = self->_responseScript;
      self->_responseScript = 0;
      objc_release(responseScript);
      if ( self->_allowScripting )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v24 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        v25 = (DLWScriptItem *)objc_retainAutoreleasedReturnValue(
                                 -[DLWRuleManager responseScriptWithURLString:](
                                   v23,
                                   "responseScriptWithURLString:",
                                   v24));
        v26 = self->_responseScript;
        self->_responseScript = v25;
        objc_release(v26);
        objc_release(v24);
        objc_release(v23);
      }
      if ( -[DLWScriptStream isResponseScriptEnabled](self, "isResponseScriptEnabled") )
      {
        v27 = -[DLWHTTPMessage initEmptyWithIsRequest:](
                objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
                "initEmptyWithIsRequest:",
                0);
        v28 = self->_responseMessage;
        self->_responseMessage = v27;
        objc_release(v28);
        if ( byte_100804E10 == 1 )
        {
          v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v30 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v31 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
          -[DLWLogger log:format:](
            v29,
            "log:format:",
            3,
            CFSTR("stream <%@> proxy response script match => %@"),
            v30,
            v31);
          objc_release(v31);
          objc_release(v30);
          objc_release(v29);
        }
      }
    }
    -[DLWScriptStream resumeRemoteRead](self, "resumeRemoteRead");
  }
  else
  {
    v32 = self->_requestScript;
    self->_requestScript = 0;
    objc_release(v32);
    v33 = self->_responseScript;
    self->_responseScript = 0;
    objc_release(v33);
    v34 = self->_httpRewriteSet;
    self->_httpRewriteSet = 0;
    objc_release(v34);
    if ( byte_100804E10 == 1 )
    {
      v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v36 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v37 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
      -[DLWLogger log:format:](
        v35,
        "log:format:",
        3,
        CFSTR("stream <%@> start script X-Surge-Skip-Scripting => %@"),
        v36,
        v37);
      objc_release(v37);
      objc_release(v36);
      objc_release(v35);
    }
  }
}
