// -[DLWScriptEngine script] @ 0x10017a45c
DLWScriptItem *__cdecl -[DLWScriptEngine script](DLWScriptEngine *self, SEL a2)
{
  return (DLWScriptItem *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_script));
}
