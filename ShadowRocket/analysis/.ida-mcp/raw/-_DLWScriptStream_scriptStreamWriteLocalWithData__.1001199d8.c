// -[DLWScriptStream scriptStreamWriteLocalWithData:] @ 0x1001199d8
bool __cdecl -[DLWScriptStream scriptStreamWriteLocalWithData:](DLWScriptStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPMessage *responseMessage; // x0
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x21
  DLWLogger *v8; // x22
  const __CFString *v9; // x24
  NSNumber *v10; // x23
  DLWLogger *v11; // x0
  DLWLogger *v12; // x21
  NSNumber *v13; // x22
  DLWHTTPMessage *v14; // x0
  DLWHTTPMessage *v15; // x8
  DLWLogger *v16; // x21
  NSNumber *v17; // x22
  DLWLogger *v18; // x21
  NSNumber *v19; // x22
  DLWLogger *v20; // x21
  NSNumber *v21; // x22
  DLWLogger *v22; // x21
  NSNumber *v23; // x22
  DLWLogger *v24; // x21
  unsigned int v25; // w0
  const __CFString *v26; // x8
  DLWHTTPRequestMessage *v27; // x21
  NSNumber *v28; // x22
  NSString *v29; // x23
  NSDictionary *requestHeaders; // x0
  DLWLogger *v31; // x21
  const __CFString *v32; // x24
  NSNumber *v33; // x22
  unsigned __int8 v34; // w8
  const __CFString *userAgent; // x10
  NSString *host; // x24
  NSString *v37; // x22
  NSDictionary *v38; // x23
  id v39; // x22
  id v40; // x23
  DLWHTTPMessage *v41; // x0
  DLWScriptStream *v42; // x23
  DLWScriptItem *responseScript; // x20
  OS_dispatch_queue *v44; // x24
  DLWScriptStream *v45; // x23
  id v46; // x20
  bool v47; // w20
  DLWLogger *v48; // x21
  const __CFString *v49; // x22
  NSNumber *v50; // x20
  _QWORD v52[4]; // [xsp+28h] [xbp-A8h] BYREF
  id v53; // [xsp+48h] [xbp-88h]
  DLWScriptStream *v54; // [xsp+50h] [xbp-80h]
  _QWORD v55[2]; // [xsp+58h] [xbp-78h] BYREF
  _QWORD v56[2]; // [xsp+68h] [xbp-68h] BYREF

  v4 = objc_retain(a3);
  responseMessage = self->_responseMessage;
  if ( !responseMessage )
  {
    if ( self->_responseStatus != 2 || !-[DLWScriptStream isResponseScriptEnabled](self, "isResponseScriptEnabled") )
    {
      if ( byte_100804E10 == 1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("stream <%@> script http response message NULL"), v21);
        objc_release(v21);
        objc_release(v20);
      }
      if ( !self->_responseDraining )
        -[DLWScriptStream writeLocalWithData:](self, "writeLocalWithData:", v4);
      if ( (unsigned int)-[DLWScriptStream isResponseCompleted](self, "isResponseCompleted") )
      {
        if ( byte_100804E10 == 1 )
        {
          v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v22,
            "log:format:",
            3,
            CFSTR("stream <%@> script http response message did drain"),
            v23);
          objc_release(v23);
          objc_release(v22);
        }
        self->_responseStatus = 2;
        self->_responseDraining = 0;
        -[DLWScriptStream resumeLocalRead](self, "resumeLocalRead");
      }
      goto LABEL_67;
    }
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("stream <%@> script http response message create"), v13);
      objc_release(v13);
      objc_release(v12);
    }
    v14 = -[DLWHTTPMessage initEmptyWithIsRequest:](
            objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
            "initEmptyWithIsRequest:",
            0);
    v15 = self->_responseMessage;
    self->_responseMessage = v14;
    objc_release(v15);
    responseMessage = self->_responseMessage;
    if ( !responseMessage )
    {
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("stream <%@> script http response message == NULL"), v17);
        objc_release(v17);
        objc_release(v16);
      }
      -[DLWScriptStream writeLocalWithData:](self, "writeLocalWithData:", v4);
      goto LABEL_67;
    }
  }
  if ( !-[DLWHTTPMessage appendData:](responseMessage, "appendData:", v4) )
  {
    if ( byte_100804E10 == 1 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v18,
        "log:format:",
        3,
        CFSTR("stream <%@> script http response append bytes == false"),
        v19);
      objc_release(v19);
      v11 = v18;
LABEL_20:
      objc_release(v11);
    }
LABEL_21:
    -[DLWScriptStream writeResponseMessage](self, "writeResponseMessage");
LABEL_67:
    v47 = 1;
    goto LABEL_68;
  }
  self->_responseLength += (unsigned __int64)objc_msgSend(v4, "length");
  v6 = -[DLWScriptItem maxSize](self->_responseScript, "maxSize");
  if ( v6 )
  {
    v7 = v6;
    if ( self->_responseLength > v6 )
    {
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
          v9 = CFSTR("tcp");
        else
          v9 = CFSTR("proxy");
        v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v8,
          "log:format:",
          3,
          CFSTR("%@ stream <%@> script http response max size  %llu > %lu"),
          v9,
          v10,
          -[DLWScriptStream responseLength](self, "responseLength"),
          v7);
        objc_release(v10);
        v11 = v8;
        goto LABEL_20;
      }
      goto LABEL_21;
    }
  }
  if ( -[DLWScriptItem requiresBody](self->_responseScript, "requiresBody")
    || -[DLWHTTPRewriteSet isResponseBodyRequired](self->_httpRewriteSet, "isResponseBodyRequired") )
  {
    if ( !(unsigned int)-[DLWScriptStream isResponseCompleted](self, "isResponseCompleted") )
      goto LABEL_67;
    if ( byte_100804E10 == 1 )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v25 = -[DLWScriptStream isTcpStream](self, "isTcpStream");
      v26 = CFSTR("proxy");
      if ( v25 )
        v26 = CFSTR("tcp");
      -[DLWLogger log:format:](
        v24,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> script http response completed"),
        v26,
        self->_uuid);
      objc_release(v24);
    }
    self->_responseStatus = 2;
  }
  else
  {
    if ( ((unsigned __int8)-[DLWScriptStream isResponseHeaderCompleted](self, "isResponseHeaderCompleted") & 1) == 0 )
    {
      if ( byte_100804E10 )
      {
        v48 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
          v49 = CFSTR("tcp");
        else
          v49 = CFSTR("proxy");
        v50 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v48,
          "log:format:",
          3,
          CFSTR("%@ stream <%@> script http response header completed == false"),
          v49,
          v50);
        objc_release(v50);
        objc_release(v48);
      }
      goto LABEL_67;
    }
    if ( byte_100804E10 )
    {
      v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v32 = CFSTR("tcp");
      else
        v32 = CFSTR("proxy");
      v33 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v31,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> script http response suspend data read"),
        v32,
        v33);
      objc_release(v33);
      objc_release(v31);
    }
    if ( (unsigned int)-[DLWScriptStream isResponseHeaderCompleted](self, "isResponseHeaderCompleted") )
      v34 = 2;
    else
      v34 = 1;
    self->_responseStatus = v34;
    if ( self->_responseScript )
      -[DLWScriptStream suspendRemoteRead](self, "suspendRemoteRead");
  }
  if ( -[DLWHTTPRewriteSet isResponseEnabled](self->_httpRewriteSet, "isResponseEnabled") )
  {
    -[DLWHTTPRewriteSet executeWithHTTPResponse:uuid:](
      self->_httpRewriteSet,
      "executeWithHTTPResponse:uuid:",
      self->_responseMessage,
      self->_uuid);
    if ( !self->_responseScript )
    {
      -[DLWScriptStream sendHTTPRewriteResponse](self, "sendHTTPRewriteResponse");
      goto LABEL_67;
    }
  }
  v27 = objc_retainAutoreleasedReturnValue(
          +[DLWHTTPRequestMessage messageWithUrlString:method:](
            &OBJC_CLASS___DLWHTTPRequestMessage,
            "messageWithUrlString:method:",
            self->_url,
            self->_method));
  v28 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
  v29 = objc_retainAutoreleasedReturnValue(-[NSNumber stringValue](v28, "stringValue"));
  -[DLWScriptMessage setId:](v27, "setId:", v29);
  objc_release(v29);
  objc_release(v28);
  if ( self->_requestHeaders )
  {
    -[DLWScriptHTTPMessage setHeaders:](v27, "setHeaders:");
    requestHeaders = self->_requestHeaders;
    self->_requestHeaders = 0;
  }
  else
  {
    if ( self->_userAgent )
      userAgent = (const __CFString *)self->_userAgent;
    else
      userAgent = CFSTR("curl/7.79.1");
    v55[0] = CFSTR("User-Agent");
    v55[1] = CFSTR("Host");
    v56[0] = userAgent;
    host = self->_host;
    v37 = host;
    if ( !host )
      v37 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    v56[1] = v37;
    v38 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v56,
              v55,
              2));
    -[DLWScriptHTTPMessage setHeaders:](v27, "setHeaders:", v38);
    objc_release(v38);
    if ( host )
      goto LABEL_60;
    requestHeaders = (NSDictionary *)v37;
  }
  objc_release(requestHeaders);
LABEL_60:
  v39 = objc_retainAutoreleasedReturnValue(
          +[DLWHTTPResponseMessage messageFromHTTPMessage:requiresBody:binaryBodyMode:](
            &OBJC_CLASS___DLWHTTPResponseMessage,
            "messageFromHTTPMessage:requiresBody:binaryBodyMode:",
            self->_responseMessage,
            -[DLWScriptItem requiresBody](self->_responseScript, "requiresBody"),
            -[DLWScriptItem binaryBodyMode](self->_responseScript, "binaryBodyMode")));
  v40 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage uuid](v27, "uuid"));
  objc_msgSend(v39, "setId:", v40);
  objc_release(v40);
  v41 = self->_responseMessage;
  self->_responseMessage = 0;
  objc_release(v41);
  self->_responseLength = 0;
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x100000);
  v42 = objc_retain(self);
  responseScript = self->_responseScript;
  v44 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v42, "queue"));
  v52[0] = _NSConcreteStackBlock;
  v52[1] = 3254779904LL;
  v52[2] = sub_10011A2B0;
  v52[3] = &unk_10071BB50;
  v53 = v42;
  v54 = v42;
  v45 = objc_retain(v42);
  v46 = objc_retainAutoreleasedReturnValue(
          -[DLWScriptItem evaluateWithQueue:request:response:done:](
            responseScript,
            "evaluateWithQueue:request:response:done:",
            v44,
            v27,
            v39,
            v52));
  -[DLWScriptStream setPendingMessage:](v45, "setPendingMessage:", v46);
  objc_release(v46);
  objc_release(v44);
  objc_release(v53);
  objc_release(v45);
  objc_release(v39);
  objc_release(v27);
  v47 = 0;
LABEL_68:
  objc_release(v4);
  return v47;
}
