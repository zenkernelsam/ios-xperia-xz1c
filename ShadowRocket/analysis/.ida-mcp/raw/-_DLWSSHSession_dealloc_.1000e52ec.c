// -[DLWSSHSession dealloc] @ 0x1000e52ec size=0x44
void __cdecl -[DLWSSHSession dealloc](DLWSSHSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWSSHSession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}