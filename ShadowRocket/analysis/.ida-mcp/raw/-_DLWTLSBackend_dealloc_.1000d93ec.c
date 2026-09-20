// -[DLWTLSBackend dealloc] @ 0x1000d93ec size=0x44
void __cdecl -[DLWTLSBackend dealloc](DLWTLSBackend *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWTLSBackend closeTLS](self, "closeTLS");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWTLSBackend;
  -[DLWTLSBackend dealloc](&v3, "dealloc");
}