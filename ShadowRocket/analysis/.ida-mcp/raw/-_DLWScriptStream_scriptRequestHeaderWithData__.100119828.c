// -[DLWScriptStream scriptRequestHeaderWithData:] @ 0x100119828
void __cdecl -[DLWScriptStream scriptRequestHeaderWithData:](DLWScriptStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPMessage *requestMessage; // x0
  DLWHTTPMessage *v6; // x0
  DLWHTTPMessage *v7; // x8
  unsigned int v8; // w8
  DLWHTTPMessage *v9; // x0
  NSDictionary *v10; // x0
  NSDictionary *requestHeaders; // x8
  const __CFString *userAgent; // x10
  NSString *host; // x23
  NSString *v14; // x21
  NSDictionary *v15; // x0
  NSDictionary *v16; // x8
  _QWORD v17[2]; // [xsp+8h] [xbp-58h] BYREF
  _QWORD v18[2]; // [xsp+18h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  requestMessage = self->_requestMessage;
  if ( !requestMessage )
  {
    v6 = -[DLWHTTPMessage initEmptyWithIsRequest:](
           objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
           "initEmptyWithIsRequest:",
           1);
    v7 = self->_requestMessage;
    self->_requestMessage = v6;
    objc_release(v7);
    requestMessage = self->_requestMessage;
  }
  v8 = -[DLWHTTPMessage appendData:](requestMessage, "appendData:", v4);
  v9 = self->_requestMessage;
  if ( !v8 )
    goto LABEL_6;
  if ( -[DLWHTTPMessage isHeaderComplete](v9, "isHeaderComplete") )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage allHeaderFields](self->_requestMessage, "allHeaderFields"));
    requestHeaders = self->_requestHeaders;
    self->_requestHeaders = v10;
    objc_release(requestHeaders);
    v9 = self->_requestMessage;
LABEL_6:
    self->_requestMessage = 0;
    objc_release(v9);
  }
  if ( !self->_requestMessage && !self->_requestHeaders )
  {
    if ( self->_userAgent )
      userAgent = (const __CFString *)self->_userAgent;
    else
      userAgent = CFSTR("curl/7.79.1");
    v17[0] = CFSTR("User-Agent");
    v17[1] = CFSTR("Host");
    v18[0] = userAgent;
    host = self->_host;
    v14 = host;
    if ( !host )
      v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    v18[1] = v14;
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v18,
              v17,
              2));
    v16 = self->_requestHeaders;
    self->_requestHeaders = v15;
    objc_release(v16);
    if ( !host )
      objc_release(v14);
  }
  objc_release(v4);
}
