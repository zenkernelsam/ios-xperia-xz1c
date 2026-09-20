// -[DLWScriptContext recycle] @ 0x1001b27dc
void __cdecl -[DLWScriptContext recycle](DLWScriptContext *self, SEL a2)
{
  NSURLSession *session; // x0
  NSURLSession *v4; // x0
  NSURLSession *proxySession; // x0
  NSURLSession *v6; // x0

  session = self->_session;
  if ( session )
  {
    -[NSURLSession finishTasksAndInvalidate](session, "finishTasksAndInvalidate");
    v4 = self->_session;
    self->_session = 0;
    objc_release(v4);
  }
  proxySession = self->_proxySession;
  if ( proxySession )
  {
    -[NSURLSession finishTasksAndInvalidate](proxySession, "finishTasksAndInvalidate");
    v6 = self->_proxySession;
    self->_proxySession = 0;
    objc_release(v6);
  }
}
