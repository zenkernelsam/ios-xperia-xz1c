// -[DLWTailscaleTunnel updateAvailabilityOnQueue] @ 0x10013cb6c size=0xac
void __cdecl -[DLWTailscaleTunnel updateAvailabilityOnQueue](DLWTailscaleTunnel *self, SEL a2)
{
  DLWTailscaleRouteState *v3; // x20
  DLWServer *v4; // x21
  DLWTailscaleSocket *v5; // x0
  unsigned __int8 v6; // w22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routeState](self, "routeState"));
  if ( -[DLWTailscaleTunnel running](self, "running") && -[DLWTailscaleTunnel enabled](self, "enabled") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState server](v3, "server"));
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v3, "socket"));
      v6 = v5 != 0;
      objc_release(v5);
    }
    else
    {
      v6 = 0;
    }
    objc_release(v4);
  }
  else
  {
    v6 = 0;
  }
  atomic_store(v6, (unsigned __int8 *)&self->_routeAvailable);
  atomic_store(v6, (unsigned __int8 *)&self->_exitNodeAvailable);
  objc_release(v3);
}