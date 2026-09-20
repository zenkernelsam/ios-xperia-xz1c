// -[DLWHTTP3Session dealloc] @ 0x100055200 size=0x44
void __cdecl -[DLWHTTP3Session dealloc](DLWHTTP3Session *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWHTTP3Session;
  -[DLWHTTPSession dealloc](&v3, "dealloc");
}