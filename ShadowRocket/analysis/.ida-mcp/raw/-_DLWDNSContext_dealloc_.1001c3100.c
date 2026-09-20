// -[DLWDNSContext dealloc] @ 0x1001c3100
void __cdecl -[DLWDNSContext dealloc](DLWDNSContext *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  CFRelease(self->_dummyMap);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWDNSContext;
  -[DLWDNSContext dealloc](&v3, "dealloc");
}
