// -[DLWMkcpDataSegment dealloc] @ 0x100450d3c
void __cdecl -[DLWMkcpDataSegment dealloc](DLWMkcpDataSegment *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMkcpDataSegment setPayload:](self, "setPayload:", 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWMkcpDataSegment;
  -[DLWMkcpDataSegment dealloc](&v3, "dealloc");
}
