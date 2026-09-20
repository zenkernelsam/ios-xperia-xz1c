// -[DLWScriptItem setMessage:] @ 0x10000a760
void __cdecl -[DLWScriptItem setMessage:](DLWScriptItem *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_message, a3);
}
