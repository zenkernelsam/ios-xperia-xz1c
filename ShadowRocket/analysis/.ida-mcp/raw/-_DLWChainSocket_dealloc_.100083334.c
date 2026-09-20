// -[DLWChainSocket dealloc] @ 0x100083334 size=0x68
void __cdecl -[DLWChainSocket dealloc](DLWChainSocket *self, SEL a2)
{
  DLWChainTransport *v3; // x20
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  -[DLWChainTransport teardown](v3, "teardown");
  objc_release(v3);
  -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", 0);
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWChainSocket;
  -[DLWChainSocket dealloc](&v4, "dealloc");
}