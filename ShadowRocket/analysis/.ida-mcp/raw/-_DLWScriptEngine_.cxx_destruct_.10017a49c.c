// -[DLWScriptEngine .cxx_destruct] @ 0x10017a49c
void __cdecl -[DLWScriptEngine .cxx_destruct](DLWScriptEngine *self, SEL a2)
{
  objc_storeStrong((id *)&self->_name, 0);
  objc_destroyWeak((id *)&self->_script);
  objc_storeStrong((id *)&self->_message, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
}
