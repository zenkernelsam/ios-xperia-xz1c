// -[DLWHysteriaSession dealloc] @ 0x10019bf98 size=0x44
void __cdecl -[DLWHysteriaSession dealloc](DLWHysteriaSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}