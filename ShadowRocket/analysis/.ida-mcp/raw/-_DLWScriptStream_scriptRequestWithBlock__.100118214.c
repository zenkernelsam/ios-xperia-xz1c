// -[DLWScriptStream scriptRequestWithBlock:] @ 0x100118214
void __cdecl -[DLWScriptStream scriptRequestWithBlock:](DLWScriptStream *self, SEL a2, id a3)
{
  void (__fastcall **v4)(_QWORD); // x19
  NSString *url; // x21
  DLWURLChangeDetector *v6; // x22
  DLWRuleManager *v7; // x21
  DLWHTTPRewriteSet *v8; // x0
  DLWHTTPRewriteSet *httpRewriteSet; // x8
  DLWHTTPRewriteSet *v10; // x0
  DLWScriptStream *v11; // x20
  NSObject *v12; // x21
  DLWScriptStream *v13; // x20
  DLWLogger *v14; // x0
  DLWScriptItem *requestScript; // x0
  DLWScriptItem *responseScript; // x0
  DLWHTTPRewriteSet *v17; // x0
  DLWLogger *v18; // x21
  NSNumber *v19; // x22
  NSString *v20; // x20
  _QWORD block[4]; // [xsp+10h] [xbp-60h] BYREF
  id v22; // [xsp+30h] [xbp-40h]
  id v23; // [xsp+38h] [xbp-38h]

  v4 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  url = self->_url;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream urlDetector](self, "urlDetector"));
  -[DLWURLChangeDetector setUrl:](v6, "setUrl:", url);
  objc_release(v6);
  if ( -[DLWURLChangeDetector isRewriteEnabled](self->_urlDetector, "isRewriteEnabled") )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v8 = (DLWHTTPRewriteSet *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpRewriteWithURLString:](v7, "httpRewriteWithURLString:", self->_url));
    httpRewriteSet = self->_httpRewriteSet;
    self->_httpRewriteSet = v8;
    objc_release(httpRewriteSet);
    objc_release(v7);
  }
  else
  {
    v10 = self->_httpRewriteSet;
    if ( v10 )
      -[DLWHTTPRewriteSet reset](v10, "reset");
  }
  if ( self->_allowScripting || -[DLWHTTPRewriteSet count](self->_httpRewriteSet, "count") )
  {
    v11 = objc_retain(self);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v11, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100118474;
    block[3] = &unk_100718418;
    v22 = v11;
    v23 = objc_retain(v4);
    v13 = objc_retain(v11);
    dispatch_async(v12, block);
    objc_release(v12);
    objc_release(v23);
    objc_release(v22);
    v14 = (DLWLogger *)v13;
  }
  else
  {
    requestScript = self->_requestScript;
    self->_requestScript = 0;
    objc_release(requestScript);
    responseScript = self->_responseScript;
    self->_responseScript = 0;
    objc_release(responseScript);
    v17 = self->_httpRewriteSet;
    self->_httpRewriteSet = 0;
    objc_release(v17);
    v4[2](v4);
    if ( byte_100804E10 != 1 )
      goto LABEL_9;
    v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    -[DLWLogger log:format:](
      v18,
      "log:format:",
      3,
      CFSTR("stream <%@> script request block X-Surge-Skip-Scripting => %@"),
      v19,
      v20);
    objc_release(v20);
    objc_release(v19);
    v14 = v18;
  }
  objc_release(v14);
LABEL_9:
  objc_release(v4);
}
