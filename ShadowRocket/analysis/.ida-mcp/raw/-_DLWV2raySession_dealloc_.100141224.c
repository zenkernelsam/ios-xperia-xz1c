// -[DLWV2raySession dealloc] @ 0x100141224 size=0x44
void __cdecl -[DLWV2raySession dealloc](DLWV2raySession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWV2raySession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}