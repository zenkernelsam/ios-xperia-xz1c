// -[DLWHTTP2Session dealloc] @ 0x1000fd0a8 size=0x44
void __cdecl -[DLWHTTP2Session dealloc](DLWHTTP2Session *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWHTTP2Session;
  -[DLWHTTPSession dealloc](&v3, "dealloc");
}