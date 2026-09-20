// -[DLWTrustTunnelBackend initWithServer:delegate:] @ 0x100110d74 size=0x54
DLWTrustTunnelBackend *__cdecl -[DLWTrustTunnelBackend initWithServer:delegate:](
        DLWTrustTunnelBackend *self,
        SEL a2,
        id a3,
        id a4)
{
  DLWTrustTunnelBackend *v4; // x0
  DLWTrustTunnelBackend *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWTrustTunnelBackend;
  v4 = -[DLWBackend initWithServer:delegate:](&v7, "initWithServer:delegate:", a3, a4);
  v5 = v4;
  if ( v4 )
    -[DLWUoTBackend setIsTrustTunnel:](v4, "setIsTrustTunnel:", 1);
  return v5;
}