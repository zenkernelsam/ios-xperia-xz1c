// -[DLWXHTTP2Socket dealloc] @ 0x1000bdbac
void __cdecl -[DLWXHTTP2Socket dealloc](DLWXHTTP2Socket *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWXHTTP2Socket cleanup](self, "cleanup");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWXHTTP2Socket;
  -[DLWXHTTP2Socket dealloc](&v3, "dealloc");
}
