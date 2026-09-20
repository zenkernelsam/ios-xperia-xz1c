// -[GCDSSLSession dealloc] @ 0x1002320e4 size=0x44
void __cdecl -[GCDSSLSession dealloc](GCDSSLSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[GCDSSLSession invalidate](self, "invalidate");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___GCDSSLSession;
  -[GCDSSLSession dealloc](&v3, "dealloc");
}