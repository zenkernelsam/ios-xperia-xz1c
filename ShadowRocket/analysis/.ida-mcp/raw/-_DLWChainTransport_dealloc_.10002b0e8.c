// -[DLWChainTransport dealloc] @ 0x10002b0e8
void __cdecl -[DLWChainTransport dealloc](DLWChainTransport *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWChainTransport teardown](self, "teardown");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWChainTransport;
  -[DLWChainTransport dealloc](&v3, "dealloc");
}
