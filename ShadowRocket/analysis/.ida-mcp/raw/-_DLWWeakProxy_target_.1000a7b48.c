// -[DLWWeakProxy target] @ 0x1000a7b48
id __cdecl -[DLWWeakProxy target](DLWWeakProxy *self, SEL a2)
{
  return objc_autoreleaseReturnValue(objc_loadWeakRetained(&self->_target));
}
