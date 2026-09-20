// -[DLWTailscaleTunnel magicDNSResultForHost:] @ 0x10013da9c size=0xb4
id __cdecl -[DLWTailscaleTunnel magicDNSResultForHost:](DLWTailscaleTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 v5; // w8
  DLWTailscaleRouteState *v6; // x20
  DLWTailscaleSocket *v7; // x22
  id v8; // x21

  v4 = objc_retain(a3);
  v5 = atomic_load((unsigned __int8 *)&self->_routeAvailable);
  if ( (v5 & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routeState](self, "routeState"));
    if ( -[DLWTailscaleTunnel routeStateCanRoute:](self, "routeStateCanRoute:", v6) )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v6, "socket"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket magicDNSResultForName:](v7, "magicDNSResultForName:", v4));
      objc_release(v7);
    }
    else
    {
      v8 = 0;
    }
    objc_release(v6);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}