// -[DLWScriptJSCBridge makeHttpAPI] @ 0x1001030ac
id __cdecl -[DLWScriptJSCBridge makeHttpAPI](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptHttpApiBridge *httpAPI; // x0
  DLWScriptHttpApiBridge *v4; // x0
  DLWScriptHttpApiBridge *v5; // x8

  httpAPI = self->_httpAPI;
  if ( !httpAPI )
  {
    v4 = (DLWScriptHttpApiBridge *)objc_opt_new(&OBJC_CLASS___DLWScriptHttpApiBridge, a2);
    v5 = self->_httpAPI;
    self->_httpAPI = v4;
    objc_release(v5);
    httpAPI = self->_httpAPI;
  }
  return objc_autoreleaseReturnValue(objc_retain(httpAPI));
}
