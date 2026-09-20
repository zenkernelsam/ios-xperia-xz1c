// -[DLWScriptRequestTask setRequest:] @ 0x100015578
void __cdecl -[DLWScriptRequestTask setRequest:](DLWScriptRequestTask *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_request, a3);
}
