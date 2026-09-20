// -[DLWChainBackend setDelegate:] @ 0x10010d7fc size=0x8c
void __cdecl -[DLWChainBackend setDelegate:](DLWChainBackend *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackend *backend; // x0
  DLWChainBackend *v6; // x2
  DLWBackend *forward; // x0
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWChainBackend;
  -[DLWBackend setDelegate:](&v8, "setDelegate:", v4);
  backend = self->_backend;
  if ( backend )
  {
    if ( v4 )
      v6 = self;
    else
      v6 = 0;
    -[DLWBackend setDelegate:](backend, "setDelegate:", v6);
  }
  forward = self->_forward;
  if ( forward )
    -[DLWBackend setDelegate:](forward, "setDelegate:", v4);
  objc_release(v4);
}