// -[GCDXTLSParser dealloc] @ 0x100233dd0
void __cdecl -[GCDXTLSParser dealloc](GCDXTLSParser *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[GCDXTLSParser cleanup](self, "cleanup");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___GCDXTLSParser;
  -[GCDXTLSParser dealloc](&v3, "dealloc");
}
