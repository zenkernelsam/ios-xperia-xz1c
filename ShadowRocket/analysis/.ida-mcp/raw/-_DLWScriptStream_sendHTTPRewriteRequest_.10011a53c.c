// -[DLWScriptStream sendHTTPRewriteRequest] @ 0x10011a53c
void __cdecl -[DLWScriptStream sendHTTPRewriteRequest](DLWScriptStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  const __CFString *v4; // x22
  NSNumber *v5; // x21
  id v6; // x20
  DLWHTTPMessage *requestMessage; // x0
  void (__fastcall **v8)(_QWORD); // x21
  id scriptBlock; // x0

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
      v4 = CFSTR("tcp");
    else
      v4 = CFSTR("proxy");
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("%@ stream <%@> send header rewrite request"), v4, v5);
    objc_release(v5);
    objc_release(v3);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage messageData](self->_requestMessage, "messageData"));
  requestMessage = self->_requestMessage;
  self->_requestMessage = 0;
  objc_release(requestMessage);
  if ( self->_scriptBlock )
  {
    -[DLWScriptStream prependScriptPendingData:](self, "prependScriptPendingData:", v6);
    v8 = (void (__fastcall **)(_QWORD))objc_retainBlock(self->_scriptBlock);
    scriptBlock = self->_scriptBlock;
    self->_scriptBlock = 0;
    objc_release(scriptBlock);
    if ( v8 )
      v8[2](v8);
    objc_release(v8);
  }
  else
  {
    -[DLWScriptStream writeRemoteWithData:](self, "writeRemoteWithData:", v6);
  }
  objc_release(v6);
}
