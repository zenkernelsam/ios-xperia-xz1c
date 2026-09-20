// -[DLWTailscaleTunnel routingServerRequiringExitNode:] @ 0x10013db50 size=0xbc
id __cdecl -[DLWTailscaleTunnel routingServerRequiringExitNode:](DLWTailscaleTunnel *self, SEL a2, bool a3)
{
  __int64 v3; // x8
  unsigned __int8 v4; // w8
  _BOOL4 v5; // w20
  DLWTailscaleRouteState *v7; // x19
  DLWTailscaleSocket *v8; // x20
  unsigned int v9; // w21
  DLWServer *v10; // x20

  v3 = 8;
  if ( a3 )
    v3 = 9;
  v4 = atomic_load((unsigned __int8 *)self + v3);
  if ( (v4 & 1) == 0 )
    return objc_autoreleaseReturnValue(0);
  v5 = a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routeState](self, "routeState"));
  if ( -[DLWTailscaleTunnel routeStateCanRoute:](self, "routeStateCanRoute:", v7)
    && (!v5
     || (v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v7, "socket")),
         v9 = -[DLWTailscaleSocket hasExitNodeRouting](v8, "hasExitNodeRouting"),
         objc_release(v8),
         v9)) )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState server](v7, "server"));
  }
  else
  {
    v10 = 0;
  }
  objc_release(v7);
  return objc_autoreleaseReturnValue(v10);
}