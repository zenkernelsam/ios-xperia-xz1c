// -[DLWHTTP2H1ConnectionWrapper dealloc] @ 0x1000edcfc
void __cdecl -[DLWHTTP2H1ConnectionWrapper dealloc](DLWHTTP2H1ConnectionWrapper *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWHTTP2H1ConnectionWrapper close](self, "close");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWHTTP2H1ConnectionWrapper;
  -[DLWHTTP2UpstreamBase dealloc](&v3, "dealloc");
}
