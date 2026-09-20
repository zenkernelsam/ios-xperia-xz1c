// -[DLWScriptMock .cxx_destruct] @ 0x1000a5534
void __cdecl -[DLWScriptMock .cxx_destruct](DLWScriptMock *self, SEL a2)
{
  objc_storeStrong((id *)&self->_script, 0);
  objc_storeStrong((id *)&self->_message, 0);
}
