// -[DLWChainServer init] @ 0x1001c2a8c
DLWChainServer *__cdecl -[DLWChainServer init](DLWChainServer *self, SEL a2)
{
  DLWChainServer *v2; // x0
  DLWChainServer *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWChainServer;
  v2 = -[DLWChainServer init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWChainServer reload](v2, "reload");
  return v3;
}
