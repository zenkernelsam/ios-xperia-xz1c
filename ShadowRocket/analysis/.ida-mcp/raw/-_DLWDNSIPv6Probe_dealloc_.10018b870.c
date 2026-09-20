// -[DLWDNSIPv6Probe dealloc] @ 0x10018b870
void __cdecl -[DLWDNSIPv6Probe dealloc](DLWDNSIPv6Probe *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWDNSIPv6Probe cancel](self, "cancel");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWDNSIPv6Probe;
  -[DLWDNSIPv6Probe dealloc](&v3, "dealloc");
}
