// -[DLWHTTP2H1Simulator dealloc] @ 0x1000ee87c
void __cdecl -[DLWHTTP2H1Simulator dealloc](DLWHTTP2H1Simulator *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWHTTP2H1Simulator disconnect](self, "disconnect");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWHTTP2H1Simulator;
  -[DLWHTTP2H1Simulator dealloc](&v3, "dealloc");
}
