// -[DLWTailscaleTunnel routeStateCanRoute:] @ 0x10013d9ec size=0xb0
bool __cdecl -[DLWTailscaleTunnel routeStateCanRoute:](DLWTailscaleTunnel *self, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  void *v5; // x21
  void *v6; // x23
  unsigned __int8 v7; // w22

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "server"));
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "socket"));
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "socket"));
      v7 = (unsigned __int8)objc_msgSend(v6, "canRouteUsingLiveOrOnDemandSnapshot");
      objc_release(v6);
    }
    else
    {
      v7 = 0;
    }
    objc_release(v5);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  objc_release(v3);
  return v7;
}