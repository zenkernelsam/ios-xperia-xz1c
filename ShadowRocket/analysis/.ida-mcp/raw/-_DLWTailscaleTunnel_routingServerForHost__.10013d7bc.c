// -[DLWTailscaleTunnel routingServerForHost:] @ 0x10013d7bc size=0x180
id __cdecl -[DLWTailscaleTunnel routingServerForHost:](DLWTailscaleTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 v5; // w8
  char v6; // w22
  DLWTailscaleRouteState *v7; // x21
  DLWTailscaleSocket *v8; // x20
  unsigned int v9; // w22
  DLWServer *v10; // x20
  _BYTE v12[16]; // [xsp+Ch] [xbp-34h] BYREF
  _BYTE v13[4]; // [xsp+1Ch] [xbp-24h] BYREF

  v4 = objc_retain(a3);
  if ( !objc_msgSend(v4, "length") )
    goto LABEL_16;
  v5 = atomic_load((unsigned __int8 *)&self->_routeAvailable);
  if ( (v5 & 1) == 0 )
    goto LABEL_16;
  if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v4), "UTF8String"), v13) == 1 )
  {
    if ( !-[DLWTailscaleTunnel shouldRouteIPv4Address:](self, "shouldRouteIPv4Address:", v13) )
      goto LABEL_16;
LABEL_8:
    v6 = 1;
    goto LABEL_12;
  }
  if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v4), "UTF8String"), v12) == 1 )
  {
    if ( !-[DLWTailscaleTunnel shouldRouteIPv6Address:](self, "shouldRouteIPv6Address:", v12) )
    {
LABEL_16:
      v10 = 0;
      goto LABEL_17;
    }
    goto LABEL_8;
  }
  if ( objc_msgSend(v4, "rangeOfString:", CFSTR(".")) != (void *)0x7FFFFFFFFFFFFFFFLL
    && !(unsigned int)objc_msgSend(v4, "hasSuffix:", CFSTR(".ts.net")) )
  {
    goto LABEL_16;
  }
  v6 = 0;
LABEL_12:
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routeState](self, "routeState"));
  if ( -[DLWTailscaleTunnel routeStateCanRoute:](self, "routeStateCanRoute:", v7)
    && ((v6 & 1) != 0
     || (v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v7, "socket")),
         v9 = -[DLWTailscaleSocket canResolveMagicDNSName:](v8, "canResolveMagicDNSName:", v4),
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
LABEL_17:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}