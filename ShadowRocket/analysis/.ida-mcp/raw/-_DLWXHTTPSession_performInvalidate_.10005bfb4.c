// -[DLWXHTTPSession performInvalidate] @ 0x10005bfb4 size=0x48
void __cdecl -[DLWXHTTPSession performInvalidate](DLWXHTTPSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWXHTTPSession;
  -[DLWMuxSession performInvalidate](&v3, "performInvalidate");
  -[DLWXHTTPSession cleanup](self, "cleanup");
}