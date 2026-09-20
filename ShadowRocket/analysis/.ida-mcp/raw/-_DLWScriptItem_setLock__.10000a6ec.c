// -[DLWScriptItem setLock:] @ 0x10000a6ec
void __cdecl -[DLWScriptItem setLock:](DLWScriptItem *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_lock, a3);
}
