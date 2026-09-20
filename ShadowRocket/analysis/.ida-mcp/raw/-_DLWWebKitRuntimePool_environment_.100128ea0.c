// -[DLWWebKitRuntimePool environment] @ 0x100128ea0
DLWScriptEnvironment *__cdecl -[DLWWebKitRuntimePool environment](DLWWebKitRuntimePool *self, SEL a2)
{
  DLWScriptEnvironment *environment; // x0
  DLWScriptEnvironment *v4; // x0
  DLWScriptEnvironment *v5; // x8

  environment = self->_environment;
  if ( !environment )
  {
    v4 = (DLWScriptEnvironment *)objc_opt_new(&OBJC_CLASS___DLWScriptEnvironment, a2);
    v5 = self->_environment;
    self->_environment = v4;
    objc_release(v5);
    environment = self->_environment;
  }
  return objc_retainAutoreleaseReturnValue(environment);
}
