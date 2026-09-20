// -[DLWSSRRelay dealloc] @ 0x1001ca49c
void __cdecl -[DLWSSRRelay dealloc](DLWSSRRelay *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWSSRRelay close](self, "close");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWSSRRelay;
  -[DLWSSRRelay dealloc](&v3, "dealloc");
}
