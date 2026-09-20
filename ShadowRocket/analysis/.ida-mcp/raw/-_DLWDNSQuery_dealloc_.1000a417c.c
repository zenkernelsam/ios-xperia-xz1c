// -[DLWDNSQuery dealloc] @ 0x1000a417c
void __cdecl -[DLWDNSQuery dealloc](DLWDNSQuery *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWDNSQuery endQueryTimeout](self, "endQueryTimeout");
  -[DLWDNSQuery drainCallbacksWithResult:state:](self, "drainCallbacksWithResult:state:", 0, 2);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWDNSQuery;
  -[DLWDNSQuery dealloc](&v3, "dealloc");
}
