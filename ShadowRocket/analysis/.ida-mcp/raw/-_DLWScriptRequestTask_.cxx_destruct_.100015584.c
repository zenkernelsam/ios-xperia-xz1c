// -[DLWScriptRequestTask .cxx_destruct] @ 0x100015584
void __cdecl -[DLWScriptRequestTask .cxx_destruct](DLWScriptRequestTask *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_request);
  objc_storeStrong((id *)&self->_method, 0);
  objc_storeStrong((id *)&self->_callback, 0);
  objc_storeStrong((id *)&self->_urlOrOptions, 0);
}
