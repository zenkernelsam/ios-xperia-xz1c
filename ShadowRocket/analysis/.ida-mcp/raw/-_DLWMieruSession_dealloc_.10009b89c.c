// -[DLWMieruSession dealloc] @ 0x10009b89c size=0x44
void __cdecl -[DLWMieruSession dealloc](DLWMieruSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWMieruSession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}