// -[DLWScriptTimerTask invalidate] @ 0x1001c3eb8
void __cdecl -[DLWScriptTimerTask invalidate](DLWScriptTimerTask *self, SEL a2)
{
  JSManagedValue *function; // x0
  JSManagedValue *args; // x0

  -[DLWScriptTimerTask cancelTimer](self, "cancelTimer");
  function = self->_function;
  self->_function = 0;
  objc_release(function);
  args = self->_args;
  self->_args = 0;
  objc_release(args);
  objc_storeWeak((id *)&self->_scheduler, 0);
}
