// -[DLWScriptJSCBridge makeStore] @ 0x10010317c
id __cdecl -[DLWScriptJSCBridge makeStore](DLWScriptJSCBridge *self, SEL a2)
{
  id store; // x0
  DLWScriptPersistentStore *v4; // x0
  id v5; // x8

  store = self->_store;
  if ( !store )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWScriptPersistentStore sharedInstance](&OBJC_CLASS___DLWScriptPersistentStore, "sharedInstance"));
    v5 = self->_store;
    self->_store = v4;
    objc_release(v5);
    store = self->_store;
  }
  return objc_retainAutoreleaseReturnValue(store);
}
