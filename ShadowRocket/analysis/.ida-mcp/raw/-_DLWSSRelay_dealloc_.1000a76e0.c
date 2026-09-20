// -[DLWSSRelay dealloc] @ 0x1000a76e0
void __cdecl -[DLWSSRelay dealloc](DLWSSRelay *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWSSRelay close](self, "close");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWSSRelay;
  -[DLWSSRelay dealloc](&v3, "dealloc");
}
