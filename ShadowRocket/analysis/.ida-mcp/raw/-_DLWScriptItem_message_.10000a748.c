// -[DLWScriptItem message] @ 0x10000a748
DLWScriptMessage *__cdecl -[DLWScriptItem message](DLWScriptItem *self, SEL a2)
{
  return (DLWScriptMessage *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_message));
}
