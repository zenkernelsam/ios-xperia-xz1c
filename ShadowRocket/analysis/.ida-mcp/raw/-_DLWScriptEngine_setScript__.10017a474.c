// -[DLWScriptEngine setScript:] @ 0x10017a474
void __cdecl -[DLWScriptEngine setScript:](DLWScriptEngine *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_script, a3);
}
