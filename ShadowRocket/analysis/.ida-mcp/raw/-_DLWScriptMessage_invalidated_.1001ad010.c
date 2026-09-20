// -[DLWScriptMessage invalidated] @ 0x1001ad010
bool __cdecl -[DLWScriptMessage invalidated](DLWScriptMessage *self, SEL a2)
{
  unsigned __int8 v2; // w8

  v2 = atomic_load((unsigned __int8 *)&self->_invalidated);
  return v2 & 1;
}
