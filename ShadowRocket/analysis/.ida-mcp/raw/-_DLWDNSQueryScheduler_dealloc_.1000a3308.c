// -[DLWDNSQueryScheduler dealloc] @ 0x1000a3308
void __cdecl -[DLWDNSQueryScheduler dealloc](DLWDNSQueryScheduler *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWDNSQueryScheduler cancelTimer](self, "cancelTimer");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWDNSQueryScheduler;
  -[DLWDNSQueryScheduler dealloc](&v3, "dealloc");
}
