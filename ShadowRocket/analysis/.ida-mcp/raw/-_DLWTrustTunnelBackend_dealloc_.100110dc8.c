// -[DLWTrustTunnelBackend dealloc] @ 0x100110dc8 size=0x48
void __cdecl -[DLWTrustTunnelBackend dealloc](DLWTrustTunnelBackend *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWBackend setDelegate:](self, "setDelegate:", 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWTrustTunnelBackend;
  -[DLWHTTP2Backend dealloc](&v3, "dealloc");
}