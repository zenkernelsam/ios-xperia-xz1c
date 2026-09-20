// -[DLWTcpMatchScheduler dealloc] @ 0x1000b8338
void __cdecl -[DLWTcpMatchScheduler dealloc](DLWTcpMatchScheduler *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWTcpMatchScheduler invalidate](self, "invalidate");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWTcpMatchScheduler;
  -[DLWTcpMatchScheduler dealloc](&v3, "dealloc");
}
