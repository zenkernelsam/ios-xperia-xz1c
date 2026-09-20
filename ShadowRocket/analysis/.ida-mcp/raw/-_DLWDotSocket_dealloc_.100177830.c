// -[DLWDotSocket dealloc] @ 0x100177830 size=0x48
void __cdecl -[DLWDotSocket dealloc](DLWDotSocket *self, SEL a2)
{
  objc_super v2; // [xsp+0h] [xbp-10h] BYREF

  self->flags |= 1u;
  v2.receiver = self;
  v2.super_class = (Class)&OBJC_CLASS___DLWDotSocket;
  -[DLWDNSBaseSocket dealloc](&v2, "dealloc");
}