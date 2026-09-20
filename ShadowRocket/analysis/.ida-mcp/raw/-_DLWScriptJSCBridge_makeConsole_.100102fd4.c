// -[DLWScriptJSCBridge makeConsole] @ 0x100102fd4
id __cdecl -[DLWScriptJSCBridge makeConsole](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptConsoleBridge *console; // x0
  DLWScriptConsoleBridge *v4; // x0
  DLWScriptConsoleBridge *v5; // x8

  console = self->_console;
  if ( !console )
  {
    v4 = (DLWScriptConsoleBridge *)objc_opt_new(&OBJC_CLASS___DLWScriptConsoleBridge, a2);
    v5 = self->_console;
    self->_console = v4;
    objc_release(v5);
    console = self->_console;
  }
  return objc_autoreleaseReturnValue(objc_retain(console));
}
