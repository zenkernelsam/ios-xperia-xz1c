// -[DLWWeakScriptHandler .cxx_destruct] @ 0x100126724
void __cdecl -[DLWWeakScriptHandler .cxx_destruct](DLWWeakScriptHandler *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_target);
}
