// -[DLWDohSocket dealloc] @ 0x1001a55d0 size=0x48
void __cdecl -[DLWDohSocket dealloc](DLWDohSocket *self, SEL a2)
{
  objc_super v2; // [xsp+0h] [xbp-10h] BYREF

  self->flags |= 0x10u;
  v2.receiver = self;
  v2.super_class = (Class)&OBJC_CLASS___DLWDohSocket;
  -[DLWDNSBaseSocket dealloc](&v2, "dealloc");
}