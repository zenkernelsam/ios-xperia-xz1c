// -[DLWSnellSession performInvalidate] @ 0x10004b9c8 size=0xc8
void __cdecl -[DLWSnellSession performInvalidate](DLWSnellSession *self, SEL a2)
{
  DLWSnellBackend *v3; // x20
  DLWChainSocket *v4; // x20
  DLWChainSocket *v5; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWSnellSession;
  -[DLWMuxSession performInvalidate](&v6, "performInvalidate");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession backend](self, "backend"));
  -[DLWBackend setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
  -[DLWSnellSession setBackend:](self, "setBackend:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession remote](self, "remote"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession remote](self, "remote"));
    -[DLWSnellSession setRemote:](self, "setRemote:", 0);
    -[DLWChainSocket setDelegate:](v5, "setDelegate:", 0);
    -[DLWChainSocket teardown](v5, "teardown");
    objc_release(v5);
  }
}