// -[DLWScriptStream writeResponseMessage] @ 0x100117a10
void __cdecl -[DLWScriptStream writeResponseMessage](DLWScriptStream *self, SEL a2)
{
  id v3; // x20
  DLWHTTPMessage *responseMessage; // x0
  DLWScriptItem *responseScript; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage messageData](self->_responseMessage, "messageData"));
  responseMessage = self->_responseMessage;
  self->_responseMessage = 0;
  objc_release(responseMessage);
  responseScript = self->_responseScript;
  self->_responseScript = 0;
  objc_release(responseScript);
  self->_responseLength = 0;
  -[DLWScriptStream writeLocalWithData:](self, "writeLocalWithData:", v3);
  -[DLWScriptStream resumeRemoteRead](self, "resumeRemoteRead");
  -[DLWScriptStream resumeLocalRead](self, "resumeLocalRead");
  objc_release(v3);
}
