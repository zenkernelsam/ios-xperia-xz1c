// -[DLWWeakScriptHandler target] @ 0x100126700
WKScriptMessageHandler *__cdecl -[DLWWeakScriptHandler target](DLWWeakScriptHandler *self, SEL a2)
{
  return (WKScriptMessageHandler *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_target));
}
