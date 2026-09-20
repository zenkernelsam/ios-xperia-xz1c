// -[DLWCloakSession performInvalidate] @ 0x100175cc4 size=0x98
void __cdecl -[DLWCloakSession performInvalidate](DLWCloakSession *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWChainSocket *v4; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWCloakSession;
  -[DLWMuxSession performInvalidate](&v5, "performInvalidate");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession socket](self, "socket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession socket](self, "socket"));
    -[DLWCloakSession setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v4, "setDelegate:", 0);
    -[DLWChainSocket teardown](v4, "teardown");
    objc_release(v4);
  }
}