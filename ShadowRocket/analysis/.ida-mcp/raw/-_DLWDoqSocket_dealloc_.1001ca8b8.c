// -[DLWDoqSocket dealloc] @ 0x1001ca8b8 size=0x48
void __cdecl -[DLWDoqSocket dealloc](DLWDoqSocket *self, SEL a2)
{
  objc_super v2; // [xsp+0h] [xbp-10h] BYREF

  self->flags |= 0x200u;
  v2.receiver = self;
  v2.super_class = (Class)&OBJC_CLASS___DLWDoqSocket;
  -[DLWDNSBaseSocket dealloc](&v2, "dealloc");
}