// -[DLWScriptRequestTask request] @ 0x100015560
DLWScriptRequest *__cdecl -[DLWScriptRequestTask request](DLWScriptRequestTask *self, SEL a2)
{
  return (DLWScriptRequest *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_request));
}
