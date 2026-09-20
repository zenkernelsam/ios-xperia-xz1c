// -[DLWChainBackend dealloc] @ 0x10010e760 size=0x68
void __cdecl -[DLWChainBackend dealloc](DLWChainBackend *self, SEL a2)
{
  DLWBackend *forward; // x0
  DLWBackend *backend; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  forward = self->_forward;
  self->_forward = 0;
  objc_release(forward);
  backend = self->_backend;
  self->_backend = 0;
  objc_release(backend);
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWChainBackend;
  -[DLWChainBackend dealloc](&v5, "dealloc");
}