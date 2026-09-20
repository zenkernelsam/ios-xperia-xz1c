// -[DLWScriptStream isRequestHeaderRequired] @ 0x10011885c
bool __cdecl -[DLWScriptStream isRequestHeaderRequired](DLWScriptStream *self, SEL a2)
{
  return !self->_requestHeaders && self->_responseScript != 0;
}
