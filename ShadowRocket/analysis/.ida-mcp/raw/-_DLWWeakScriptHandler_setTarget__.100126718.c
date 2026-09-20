// -[DLWWeakScriptHandler setTarget:] @ 0x100126718
void __cdecl -[DLWWeakScriptHandler setTarget:](DLWWeakScriptHandler *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_target, a3);
}
