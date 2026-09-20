// -[DLWSSBackend setDelegate:] @ 0x1001bc25c size=0x60
void __cdecl -[DLWSSBackend setDelegate:](DLWSSBackend *self, SEL a2, id a3)
{
  DLWWSBackend *backend; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWSSBackend;
  -[DLWBackend setDelegate:](&v6, "setDelegate:");
  if ( !a3 )
  {
    backend = self->_backend;
    if ( backend )
      -[DLWBackend setDelegate:](backend, "setDelegate:", 0);
  }
}