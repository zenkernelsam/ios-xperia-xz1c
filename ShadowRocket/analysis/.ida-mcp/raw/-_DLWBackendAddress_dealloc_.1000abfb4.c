// -[DLWBackendAddress dealloc] @ 0x1000abfb4
void __cdecl -[DLWBackendAddress dealloc](DLWBackendAddress *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWBackendAddress cleanup](self, "cleanup");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWBackendAddress;
  -[DLWBackendAddress dealloc](&v3, "dealloc");
}
