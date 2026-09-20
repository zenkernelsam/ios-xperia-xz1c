// -[DLWTestStream tcpSocket:didReadData:withTag:] @ 0x100054458
void __cdecl -[DLWTestStream tcpSocket:didReadData:withTag:](
        DLWTestStream *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x21
  DLWNetworkUsage *v7; // x20
  DLWBackend *v8; // x0
  DLWBackend *v9; // x20
  DLWBackend *v10; // x22
  char v11; // w23
  DLWBackend *v12; // x22
  void *v13; // x20
  DLWBackend *v14; // x21
  unsigned int v15; // w22
  DLWServer *v16; // x21
  DLWLogger *v17; // x21
  NSString *v18; // x22
  int v19; // w0
  DLWServer *v20; // x21
  const __CFString *v21; // x2
  DLWServer *v22; // x21
  DLWLogger *v23; // x21
  NSString *v24; // x22
  __int64 v25; // [xsp+18h] [xbp-38h] BYREF

  v6 = objc_retain(a4);
  -[DLWTestStream setReading:](self, "setReading:", 0);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v7, "proxyInBytes:", objc_msgSend(v6, "length"));
  objc_release(v7);
  v25 = 0;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  if ( v8
    && (v9 = v8,
        v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend")),
        v11 = objc_opt_respondsToSelector(v10, "backendReadData:state:"),
        objc_release(v10),
        objc_release(v9),
        (v11 & 1) != 0) )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v12, "backendReadData:state:", v6, &v25));
    objc_release(v6);
    objc_release(v12);
    if ( v25 == 4 )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v15 = (unsigned int)-[DLWBackend backendHandshake](v14, "backendHandshake");
      objc_release(v14);
      if ( v15 )
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
        -[DLWServer setFails:](v16, "setFails:", 0);
        objc_release(v16);
        if ( !-[DLWTestStream peeked](self, "peeked") )
          -[DLWTestStream sendRequestData](self, "sendRequestData");
      }
      -[DLWTestStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
      goto LABEL_19;
    }
    if ( (v25 & 0x12) == 2 )
    {
      v22 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
      -[DLWServer setFails:](v22, "setFails:", (unsigned int)-[DLWServer fails](v22, "fails") + 1);
      objc_release(v22);
      if ( byte_100804E10 == 1 )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v24 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
        -[DLWLogger log:format:](
          v23,
          "log:format:",
          0,
          CFSTR("%@ read error => invalid backend status => %ld"),
          v24,
          v25);
        objc_release(v24);
        objc_release(v23);
      }
      v21 = CFSTR("invalid backend status");
      goto LABEL_26;
    }
  }
  else
  {
    v13 = v6;
  }
  if ( objc_msgSend(v13, "length") )
  {
    -[DLWTestStream markResponseTime](self, "markResponseTime");
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      -[DLWLogger log:format:](
        v17,
        "log:format:",
        3,
        CFSTR("%@ http response => %.*s"),
        v18,
        objc_msgSend(v13, "length"),
        objc_msgSend(objc_retainAutorelease(v13), "bytes"));
      objc_release(v18);
      objc_release(v17);
    }
    v19 = llhttp_execute(&self->parser, objc_msgSend(objc_retainAutorelease(v13), "bytes"), objc_msgSend(v13, "length"));
    if ( v19 && v19 != 21 )
    {
      v21 = CFSTR("http parse error");
    }
    else
    {
      if ( -[DLWTestStream isCompleted](self, "isCompleted") )
      {
        if ( (unsigned int)self->parser.status_code - 200 <= 0x12B )
        {
          v20 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
          -[DLWServer setFails:](v20, "setFails:", 0);
          objc_release(v20);
          -[DLWTestStream setIsSuccessful:](self, "setIsSuccessful:", 1);
        }
        v21 = CFSTR("response completed");
        goto LABEL_26;
      }
      if ( (v25 & 0x10) == 0 )
        goto LABEL_19;
      v21 = CFSTR("backend eof");
    }
LABEL_26:
    -[DLWTestStream closeWithReason:](self, "closeWithReason:", v21);
    goto LABEL_27;
  }
LABEL_19:
  -[DLWTestStream readRemoteData](self, "readRemoteData");
LABEL_27:
  objc_release(v13);
}
