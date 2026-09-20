// -[DLWScriptJSCBridge makeRocket] @ 0x1001030f4
id __cdecl -[DLWScriptJSCBridge makeRocket](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptRocket *rocket; // x0
  DLWScriptRocket *v4; // x0
  DLWScriptRocket *v5; // x8

  rocket = self->_rocket;
  if ( !rocket )
  {
    v4 = (DLWScriptRocket *)objc_opt_new(&OBJC_CLASS___DLWScriptRocket, a2);
    v5 = self->_rocket;
    self->_rocket = v4;
    objc_release(v5);
    rocket = self->_rocket;
  }
  return objc_retainAutoreleaseReturnValue(rocket);
}
