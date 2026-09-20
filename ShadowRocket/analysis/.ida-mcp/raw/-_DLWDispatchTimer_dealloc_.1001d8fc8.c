// -[DLWDispatchTimer dealloc] @ 0x1001d8fc8
void __cdecl -[DLWDispatchTimer dealloc](DLWDispatchTimer *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWDispatchTimer stop](self, "stop");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWDispatchTimer;
  -[DLWDispatchTimer dealloc](&v3, "dealloc");
}
