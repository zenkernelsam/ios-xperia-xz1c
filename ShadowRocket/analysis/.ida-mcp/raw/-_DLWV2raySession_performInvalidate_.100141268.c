// -[DLWV2raySession performInvalidate] @ 0x100141268 size=0x144
void __cdecl -[DLWV2raySession performInvalidate](DLWV2raySession *self, SEL a2)
{
  id v3; // x0
  void *v4; // x20
  id v5; // x21
  __int64 v6; // x0
  char isKindOfClass; // w22
  id v8; // x20
  DLWChainSocket *v9; // x20
  DLWChainSocket *v10; // x20
  OpenSSLContext *kcpSSLRef; // x0
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWV2raySession;
  -[DLWMuxSession performInvalidate](&v12, "performInvalidate");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
  if ( v3 )
  {
    v4 = v3;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    v6 = objc_opt_class(&OBJC_CLASS___DLWBackend);
    isKindOfClass = objc_opt_isKindOfClass(v5, v6);
    objc_release(v5);
    objc_release(v4);
    if ( (isKindOfClass & 1) != 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
      objc_msgSend(v8, "setDelegate:", 0);
      objc_release(v8);
    }
  }
  -[DLWV2raySession setBackend:](self, "setBackend:", 0);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
    -[DLWV2raySession setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v10, "setDelegate:", 0);
    -[DLWChainSocket teardown](v10, "teardown");
    objc_release(v10);
  }
  kcpSSLRef = self->kcpSSLRef;
  if ( kcpSSLRef )
  {
    OpenSSLFree(kcpSSLRef);
    self->kcpSSLRef = 0;
  }
}