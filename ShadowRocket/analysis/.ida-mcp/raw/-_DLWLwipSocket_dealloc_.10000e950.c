// -[DLWLwipSocket dealloc] @ 0x10000e950 size=0x50
void __cdecl -[DLWLwipSocket dealloc](DLWLwipSocket *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  self->flags |= 0x20u;
  -[DLWLwipSocket invalidate](self, "invalidate");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWLwipSocket;
  -[DLWLwipSocket dealloc](&v3, "dealloc");
}