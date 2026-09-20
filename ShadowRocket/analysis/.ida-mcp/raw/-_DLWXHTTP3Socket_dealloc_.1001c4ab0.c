// -[DLWXHTTP3Socket dealloc] @ 0x1001c4ab0
void __cdecl -[DLWXHTTP3Socket dealloc](DLWXHTTP3Socket *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  self->flags |= 2u;
  -[DLWXHTTP3Socket cleanup](self, "cleanup");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWXHTTP3Socket;
  -[DLWXHTTP3Socket dealloc](&v3, "dealloc");
}
