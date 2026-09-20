// -[DLWMuxSessionGroup dealloc] @ 0x10000aa34 size=0x44
void __cdecl -[DLWMuxSessionGroup dealloc](DLWMuxSessionGroup *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSessionGroup invalidate](self, "invalidate");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWMuxSessionGroup;
  -[DLWMuxSessionGroup dealloc](&v3, "dealloc");
}