// -[FMStatement dealloc] @ 0x10023b2c0
void __cdecl -[FMStatement dealloc](FMStatement *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[FMStatement close](self, "close");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___FMStatement;
  -[FMStatement dealloc](&v3, "dealloc");
}
