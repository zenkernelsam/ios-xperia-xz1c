// -[DLWScriptJSCBridge makeHttpClient] @ 0x1001031c8
id __cdecl -[DLWScriptJSCBridge makeHttpClient](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptRequest *httpClient; // x0
  DLWScriptRequest *v4; // x0
  DLWScriptRequest *v5; // x8

  httpClient = self->_httpClient;
  if ( !httpClient )
  {
    v4 = (DLWScriptRequest *)objc_opt_new(&OBJC_CLASS___DLWScriptRequest, a2);
    v5 = self->_httpClient;
    self->_httpClient = v4;
    objc_release(v5);
    httpClient = self->_httpClient;
  }
  return objc_retainAutoreleaseReturnValue(httpClient);
}
