// -[DLWTrojanBackend backend] @ 0x10013e140 size=0x58
DLWWSBackend *__cdecl -[DLWTrojanBackend backend](DLWTrojanBackend *self, SEL a2)
{
  DLWWSBackend *backend; // x0
  DLWWSBackend *v4; // x0
  DLWWSBackend *v5; // x8

  backend = self->_backend;
  if ( !backend )
  {
    v4 = -[DLWWSBackend initWithBackend:runAsPlugin:](
           objc_alloc(&OBJC_CLASS___DLWWSBackend),
           "initWithBackend:runAsPlugin:",
           self,
           0);
    v5 = self->_backend;
    self->_backend = v4;
    objc_release(v5);
    backend = self->_backend;
  }
  return objc_retainAutoreleaseReturnValue(backend);
}