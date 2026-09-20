// -[DLWAnyTLSSession dealloc] @ 0x100048e1c size=0x44
void __cdecl -[DLWAnyTLSSession dealloc](DLWAnyTLSSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWAnyTLSSession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}