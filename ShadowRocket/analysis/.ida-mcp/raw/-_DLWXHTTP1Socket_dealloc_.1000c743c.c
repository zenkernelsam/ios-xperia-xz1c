// -[DLWXHTTP1Socket dealloc] @ 0x1000c743c
void __cdecl -[DLWXHTTP1Socket dealloc](DLWXHTTP1Socket *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWXHTTP1Socket closeWithStreamId:](self, "closeWithStreamId:", 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWXHTTP1Socket;
  -[DLWXHTTP1Socket dealloc](&v3, "dealloc");
}
