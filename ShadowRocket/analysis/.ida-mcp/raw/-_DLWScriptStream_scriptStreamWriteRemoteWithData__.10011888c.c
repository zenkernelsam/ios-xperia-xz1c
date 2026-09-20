// -[DLWScriptStream scriptStreamWriteRemoteWithData:] @ 0x10011888c
bool __cdecl -[DLWScriptStream scriptStreamWriteRemoteWithData:](DLWScriptStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPMessage *requestMessage; // x0
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x21
  DLWLogger *v8; // x22
  NSNumber *v9; // x23
  DLWLogger *v10; // x0
  DLWLogger *v11; // x21
  NSNumber *v12; // x22
  DLWHTTPMessage *v13; // x0
  DLWHTTPMessage *v14; // x8
  DLWLogger *v15; // x21
  NSNumber *v16; // x22
  DLWLogger *v17; // x21
  NSNumber *v18; // x22
  NSString *v19; // x23
  bool requestDraining; // w25
  DLWLogger *v21; // x21
  NSNumber *v22; // x22
  NSString *v23; // x23
  DLWLogger *v24; // x21
  NSNumber *v25; // x22
  NSString *v26; // x23
  DLWLogger *v27; // x21
  NSNumber *v28; // x22
  NSString *v29; // x23
  DLWScriptItem *requestScript; // x0
  DLWLogger *v31; // x21
  NSNumber *v32; // x22
  NSString *v33; // x23
  DLWLogger *v34; // x21
  NSNumber *v35; // x22
  NSString *v36; // x23
  unsigned __int8 v37; // w8
  bool v38; // w20
  id v40; // x21
  NSNumber *v41; // x22
  NSString *v42; // x23
  DLWHTTPMessage *v43; // x0
  DLWScriptStream *v44; // x22
  DLWScriptItem *v45; // x20
  OS_dispatch_queue *v46; // x23
  id v47; // x21
  DLWScriptStream *v48; // x22
  id v49; // x20
  _QWORD v50[4]; // [xsp+20h] [xbp-80h] BYREF
  id v51; // [xsp+40h] [xbp-60h]
  id v52; // [xsp+48h] [xbp-58h]

  v4 = objc_retain(a3);
  requestMessage = self->_requestMessage;
  if ( !requestMessage )
  {
    if ( self->_requestStatus != 2 || !-[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
    {
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        -[DLWLogger log:format:](
          v17,
          "log:format:",
          3,
          CFSTR("stream <%@> script http request message null => %@"),
          v18,
          v19);
        objc_release(v19);
        objc_release(v18);
        objc_release(v17);
      }
      requestDraining = self->_requestDraining;
      if ( (unsigned int)-[DLWScriptStream isRequestCompleted](self, "isRequestCompleted") )
      {
        if ( byte_100804E10 == 1 )
        {
          v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
          -[DLWLogger log:format:](
            v21,
            "log:format:",
            3,
            CFSTR("stream <%@> script http request message did drain => %@"),
            v22,
            v23);
          objc_release(v23);
          objc_release(v22);
          objc_release(v21);
        }
        self->_requestStatus = 2;
        self->_requestDraining = 0;
      }
      if ( !requestDraining )
      {
        if ( ((unsigned int)-[DLWScriptStream isConnected](self, "isConnected") & 1) == 0 )
        {
          if ( byte_100804E10 == 1 )
          {
            v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v32 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
            v33 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
            -[DLWLogger log:format:](
              v31,
              "log:format:",
              3,
              CFSTR("stream <%@> script http request save script data => %@"),
              v32,
              v33);
            objc_release(v33);
            objc_release(v32);
            objc_release(v31);
          }
          -[DLWScriptStream appendScriptPendingData:](self, "appendScriptPendingData:", v4);
          goto LABEL_55;
        }
        -[DLWScriptStream sendScriptPendingData](self, "sendScriptPendingData");
        if ( byte_100804E10 == 1 )
        {
          v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v25 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
          -[DLWLogger log:format:](
            v24,
            "log:format:",
            3,
            CFSTR("stream <%@> script http request send data %@ => %ld"),
            v25,
            v26,
            objc_msgSend(v4, "length"));
          objc_release(v26);
          objc_release(v25);
          objc_release(v24);
        }
        -[DLWScriptStream writeRemoteWithData:](self, "writeRemoteWithData:", v4);
      }
      -[DLWScriptStream resumeRemoteRead](self, "resumeRemoteRead");
      goto LABEL_50;
    }
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("stream <%@> script http request message create"), v12);
      objc_release(v12);
      objc_release(v11);
    }
    v13 = -[DLWHTTPMessage initEmptyWithIsRequest:](
            objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
            "initEmptyWithIsRequest:",
            1);
    v14 = self->_requestMessage;
    self->_requestMessage = v13;
    objc_release(v14);
    requestMessage = self->_requestMessage;
  }
  if ( -[DLWHTTPMessage appendData:](requestMessage, "appendData:", v4) )
  {
    self->_requestLength += (unsigned __int64)objc_msgSend(v4, "length");
    v6 = -[DLWScriptItem maxSize](self->_requestScript, "maxSize");
    if ( v6 )
    {
      v7 = v6;
      if ( self->_requestLength > v6 )
      {
        if ( byte_100804E10 == 1 )
        {
          v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v8,
            "log:format:",
            3,
            CFSTR("stream <%@> script http request max size  %llu > %lu"),
            v9,
            -[DLWScriptStream requestLength](self, "requestLength"),
            v7);
          objc_release(v9);
          v10 = v8;
LABEL_14:
          objc_release(v10);
          goto LABEL_15;
        }
        goto LABEL_15;
      }
    }
    if ( -[DLWScriptItem requiresBody](self->_requestScript, "requiresBody")
      || -[DLWHTTPRewriteSet isRequestBodyRequired](self->_httpRewriteSet, "isRequestBodyRequired") )
    {
      if ( ((unsigned int)-[DLWScriptStream isRequestCompleted](self, "isRequestCompleted") & 1) != 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v28 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v29 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
          -[DLWLogger log:format:](
            v27,
            "log:format:",
            3,
            CFSTR("stream <%@> script http request completed => %@"),
            v28,
            v29);
          objc_release(v29);
          objc_release(v28);
          objc_release(v27);
        }
        self->_requestStatus = 2;
LABEL_34:
        if ( -[DLWHTTPRewriteSet isRequestEnabled](self->_httpRewriteSet, "isRequestEnabled") )
        {
          if ( !-[DLWHTTPRewriteSet executeWithHTTPRequest:uuid:](
                  self->_httpRewriteSet,
                  "executeWithHTTPRequest:uuid:",
                  self->_requestMessage,
                  self->_uuid) )
          {
            -[DLWScriptStream sendHTTPRewriteMock](self, "sendHTTPRewriteMock");
            goto LABEL_51;
          }
          requestScript = self->_requestScript;
          if ( !requestScript )
          {
            -[DLWScriptStream sendHTTPRewriteRequest](self, "sendHTTPRewriteRequest");
            goto LABEL_51;
          }
        }
        else
        {
          requestScript = self->_requestScript;
        }
        v40 = objc_retainAutoreleasedReturnValue(
                +[DLWHTTPRequestMessage messageFromHTTPMessage:url:requiresBody:binaryBodyMode:](
                  &OBJC_CLASS___DLWHTTPRequestMessage,
                  "messageFromHTTPMessage:url:requiresBody:binaryBodyMode:",
                  self->_requestMessage,
                  self->_url,
                  -[DLWScriptItem requiresBody](requestScript, "requiresBody"),
                  -[DLWScriptItem binaryBodyMode](self->_requestScript, "binaryBodyMode")));
        v41 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        v42 = objc_retainAutoreleasedReturnValue(-[NSNumber stringValue](v41, "stringValue"));
        objc_msgSend(v40, "setId:", v42);
        objc_release(v42);
        objc_release(v41);
        v43 = self->_requestMessage;
        self->_requestMessage = 0;
        objc_release(v43);
        self->_requestLength = 0;
        v44 = objc_retain(self);
        v45 = self->_requestScript;
        v46 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v44, "queue"));
        v50[0] = _NSConcreteStackBlock;
        v50[1] = 3254779904LL;
        v50[2] = sub_1001190A8;
        v50[3] = &unk_10071BB20;
        v51 = v44;
        v52 = v40;
        v47 = objc_retain(v40);
        v48 = objc_retain(v44);
        v49 = objc_retainAutoreleasedReturnValue(
                -[DLWScriptItem evaluateWithQueue:request:response:done:](
                  v45,
                  "evaluateWithQueue:request:response:done:",
                  v46,
                  v47,
                  0,
                  v50));
        -[DLWScriptStream setPendingMessage:](v48, "setPendingMessage:", v49);
        objc_release(v49);
        objc_release(v46);
        objc_release(v52);
        objc_release(v51);
        objc_release(v47);
        objc_release(v48);
LABEL_55:
        v38 = 0;
        goto LABEL_52;
      }
    }
    else if ( ((unsigned int)-[DLWScriptStream isRequestHeaderCompleted](self, "isRequestHeaderCompleted") & 1) != 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v35 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        v36 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        -[DLWLogger log:format:](
          v34,
          "log:format:",
          3,
          CFSTR("stream <%@> script http request suspend data read => %@"),
          v35,
          v36);
        objc_release(v36);
        objc_release(v35);
        objc_release(v34);
      }
      if ( (unsigned int)-[DLWScriptStream isRequestCompleted](self, "isRequestCompleted") )
        v37 = 2;
      else
        v37 = 1;
      self->_requestStatus = v37;
      if ( self->_requestScript )
        -[DLWScriptStream suspendLocalRead](self, "suspendLocalRead");
      goto LABEL_34;
    }
    if ( !self->_scriptBlock )
      goto LABEL_51;
LABEL_50:
    -[DLWScriptStream resumeLocalRead](self, "resumeLocalRead");
    goto LABEL_51;
  }
  if ( byte_100804E10 == 1 )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("stream <%@> script http request append bytes false"), v16);
    objc_release(v16);
    v10 = v15;
    goto LABEL_14;
  }
LABEL_15:
  -[DLWScriptStream writeRequestMessage](self, "writeRequestMessage");
LABEL_51:
  v38 = 1;
LABEL_52:
  objc_release(v4);
  return v38;
}
