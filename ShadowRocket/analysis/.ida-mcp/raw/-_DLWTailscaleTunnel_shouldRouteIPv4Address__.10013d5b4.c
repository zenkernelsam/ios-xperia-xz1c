// -[DLWTailscaleTunnel shouldRouteIPv4Address:] @ 0x10013d5b4 size=0xd4
bool __cdecl -[DLWTailscaleTunnel shouldRouteIPv4Address:](DLWTailscaleTunnel *self, SEL a2, const void *a3)
{
  const void *v3; // x19
  unsigned __int8 v5; // w8
  unsigned __int8 v6; // w8
  DLWTailscaleRouteState *v7; // x20
  DLWTailscaleSocket *v8; // x21

  v3 = a3;
  if ( a3 )
  {
    if ( *(_BYTE *)a3 == 100 && (*((_BYTE *)a3 + 1) & 0xC0) == 0x40 )
    {
      LOBYTE(v3) = 1;
    }
    else
    {
      v5 = atomic_load((unsigned __int8 *)&self->_routeAvailable);
      if ( (v5 & 1) != 0 && (v6 = atomic_load((unsigned __int8 *)&self->_subnetRoutesEnabled), (v6 & 1) != 0) )
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routeState](self, "routeState"));
        if ( -[DLWTailscaleTunnel routeStateCanRoute:](self, "routeStateCanRoute:", v7) )
        {
          v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v7, "socket"));
          LOBYTE(v3) = -[DLWTailscaleSocket hasSubnetRouteForAddress:IPv6:](v8, "hasSubnetRouteForAddress:IPv6:", v3, 0);
          objc_release(v8);
        }
        else
        {
          LOBYTE(v3) = 0;
        }
        objc_release(v7);
      }
      else
      {
        LOBYTE(v3) = 0;
      }
    }
  }
  return (char)v3;
}