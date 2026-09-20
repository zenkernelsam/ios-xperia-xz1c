// -[DLWScriptRequestTask invalidate] @ 0x10001543c
void __cdecl -[DLWScriptRequestTask invalidate](DLWScriptRequestTask *self, SEL a2)
{
  JSManagedValue *urlOrOptions; // x0
  JSManagedValue *callback; // x0

  urlOrOptions = self->_urlOrOptions;
  self->_urlOrOptions = 0;
  objc_release(urlOrOptions);
  callback = self->_callback;
  self->_callback = 0;
  objc_release(callback);
  objc_storeWeak((id *)&self->_request, 0);
}
