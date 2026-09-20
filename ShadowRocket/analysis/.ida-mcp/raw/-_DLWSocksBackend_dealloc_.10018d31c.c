// -[DLWSocksBackend dealloc] @ 0x10018d31c size=0x60
void __cdecl -[DLWSocksBackend dealloc](DLWSocksBackend *self, SEL a2)
{
  sockaddr *sockaddr; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  sockaddr = self->sockaddr;
  if ( sockaddr )
  {
    free(sockaddr);
    self->sockaddr = 0;
  }
  -[DLWSocksBackend socksChapFree](self, "socksChapFree");
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWSocksBackend;
  -[DLWSocksBackend dealloc](&v4, "dealloc");
}