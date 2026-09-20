// -[DLWTailscaleTunnel shouldRouteIPv6Address:] @ 0x10013d688 size=0x100
bool __cdecl -[DLWTailscaleTunnel shouldRouteIPv6Address:](DLWTailscaleTunnel *self, SEL a2, const void *a3)
{
  const void *v3; // x19
  unsigned __int8 v5; // w8
  unsigned __int8 v6; // w8
  DLWTailscaleRouteState *v7; // x21
  DLWTailscaleSocket *v8; // x20

  v3 = a3;
  if ( a3 )
  {
    if ( __PAIR64__(*((unsigned __int8 *)a3 + 1), *(unsigned __int8 *)a3) == 0x7A000000FDLL
      && *((_BYTE *)a3 + 2) == 17
      && *((_BYTE *)a3 + 3) == 92
      && *((unsigned __int8 *)a3 + 4) == 161
      && *((unsigned __int8 *)a3 + 5) == 224 )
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
          LOBYTE(v3) = -[DLWTailscaleSocket hasSubnetRouteForAddress:IPv6:](v8, "hasSubnetRouteForAddress:IPv6:", v3, 1);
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