// -[DLWScriptJSCBridge makeScheduler] @ 0x100103138
id __cdecl -[DLWScriptJSCBridge makeScheduler](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptScheduler *scheduler; // x0
  DLWScriptScheduler *v4; // x0
  DLWScriptScheduler *v5; // x8

  scheduler = self->_scheduler;
  if ( !scheduler )
  {
    v4 = (DLWScriptScheduler *)objc_opt_new(&OBJC_CLASS___DLWScriptScheduler, a2);
    v5 = self->_scheduler;
    self->_scheduler = v4;
    objc_release(v5);
    scheduler = self->_scheduler;
  }
  return objc_retainAutoreleaseReturnValue(scheduler);
}
