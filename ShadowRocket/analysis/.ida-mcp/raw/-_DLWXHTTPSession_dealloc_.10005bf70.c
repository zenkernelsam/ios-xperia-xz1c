// -[DLWXHTTPSession dealloc] @ 0x10005bf70 size=0x44
void __cdecl -[DLWXHTTPSession dealloc](DLWXHTTPSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWXHTTPSession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}