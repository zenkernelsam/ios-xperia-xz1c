// -[DLWScriptStream setPendingMessage:] @ 0x10011b1c4
void __cdecl -[DLWScriptStream setPendingMessage:](DLWScriptStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingMessage, a3);
}
