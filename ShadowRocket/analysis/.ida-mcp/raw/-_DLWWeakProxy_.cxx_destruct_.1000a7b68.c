// -[DLWWeakProxy .cxx_destruct] @ 0x1000a7b68
void __cdecl -[DLWWeakProxy .cxx_destruct](DLWWeakProxy *self, SEL a2)
{
  objc_destroyWeak(&self->_target);
}
