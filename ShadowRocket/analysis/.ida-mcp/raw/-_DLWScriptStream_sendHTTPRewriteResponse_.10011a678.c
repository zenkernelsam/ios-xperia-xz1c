// -[DLWScriptStream sendHTTPRewriteResponse] @ 0x10011a678
void __cdecl -[DLWScriptStream sendHTTPRewriteResponse](DLWScriptStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  const __CFString *v4; // x22
  NSNumber *v5; // x21
  id v6; // x20
  DLWHTTPMessage *responseMessage; // x0

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
      v4 = CFSTR("tcp");
    else
      v4 = CFSTR("proxy");
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("%@ stream <%@> send header rewrite response"), v4, v5);
    objc_release(v5);
    objc_release(v3);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage messageData](self->_responseMessage, "messageData"));
  responseMessage = self->_responseMessage;
  self->_responseMessage = 0;
  objc_release(responseMessage);
  -[DLWScriptStream writeLocalWithData:](self, "writeLocalWithData:", v6);
  -[DLWScriptStream resumeRemoteRead](self, "resumeRemoteRead");
  -[DLWScriptStream resumeLocalRead](self, "resumeLocalRead");
  objc_release(v6);
}
