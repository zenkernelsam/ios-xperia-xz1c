// -[DLWChainBackend hasNextChain] @ 0x10010e1c8 size=0x40
bool __cdecl -[DLWChainBackend hasNextChain](DLWChainBackend *self, SEL a2)
{
  DLWBackend *forward; // x19
  __int64 v3; // x0

  forward = self->_forward;
  v3 = objc_opt_class(&OBJC_CLASS___DLWChainBackend);
  return objc_opt_isKindOfClass(forward, v3) & 1;
}