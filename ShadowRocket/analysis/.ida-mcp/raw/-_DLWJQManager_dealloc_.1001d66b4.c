// -[DLWJQManager dealloc] @ 0x1001d66b4
void __cdecl -[DLWJQManager dealloc](DLWJQManager *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWJQManager cleanup](self, "cleanup");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWJQManager;
  -[DLWJQManager dealloc](&v3, "dealloc");
}
