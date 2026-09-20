// -[DLWKcpSession dealloc] @ 0x10016ba20 size=0x44
void __cdecl -[DLWKcpSession dealloc](DLWKcpSession *self, SEL a2)
{
  objc_super v3; // [xsp+10h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWKcpSession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}