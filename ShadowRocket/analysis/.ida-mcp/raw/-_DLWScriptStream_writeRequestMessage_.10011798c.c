// -[DLWScriptStream writeRequestMessage] @ 0x10011798c
void __cdecl -[DLWScriptStream writeRequestMessage](DLWScriptStream *self, SEL a2)
{
  id v3; // x20
  DLWHTTPMessage *requestMessage; // x0
  DLWScriptItem *requestScript; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage messageData](self->_requestMessage, "messageData"));
  requestMessage = self->_requestMessage;
  self->_requestMessage = 0;
  objc_release(requestMessage);
  requestScript = self->_requestScript;
  self->_requestScript = 0;
  objc_release(requestScript);
  self->_requestLength = 0;
  -[DLWScriptStream writeRemoteWithData:](self, "writeRemoteWithData:", v3);
  -[DLWScriptStream resumeLocalRead](self, "resumeLocalRead");
  objc_release(v3);
}
