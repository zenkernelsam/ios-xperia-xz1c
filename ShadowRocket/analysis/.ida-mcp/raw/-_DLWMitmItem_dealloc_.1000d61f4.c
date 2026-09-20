// -[DLWMitmItem dealloc] @ 0x1000d61f4
void __cdecl -[DLWMitmItem dealloc](DLWMitmItem *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMitmItem cleanup](self, "cleanup");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWMitmItem;
  -[DLWMitmItem dealloc](&v3, "dealloc");
}
