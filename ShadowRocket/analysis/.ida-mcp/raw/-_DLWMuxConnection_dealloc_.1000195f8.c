// -[DLWMuxConnection dealloc] @ 0x1000195f8
void __cdecl -[DLWMuxConnection dealloc](DLWMuxConnection *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  objc_storeWeak((id *)&self->_socketDelegate, 0);
  objc_storeWeak((id *)&self->_sessionDelegate, 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWMuxConnection;
  -[DLWMuxConnection dealloc](&v3, "dealloc");
}
