// -[DLWTunnelControlDispatcher initWithProvider:] @ 0x1001dd98c size=0x6c
DLWTunnelControlDispatcher *__cdecl -[DLWTunnelControlDispatcher initWithProvider:](
        DLWTunnelControlDispatcher *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  DLWTunnelControlDispatcher *v5; // x0
  DLWTunnelControlDispatcher *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWTunnelControlDispatcher;
  v5 = -[DLWTunnelControlDispatcher init](&v8, "init");
  v6 = v5;
  if ( v5 )
    objc_storeWeak((id *)&v5->_provider, v4);
  objc_release(v4);
  return v6;
}