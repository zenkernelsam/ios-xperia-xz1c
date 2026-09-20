// -[DLWTailscaleTunnel shouldRouteHost:] @ 0x10013d788 size=0x34
bool __cdecl -[DLWTailscaleTunnel shouldRouteHost:](DLWTailscaleTunnel *self, SEL a2, id a3)
{
  id v3; // x0
  bool v4; // w19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routingServerForHost:](self, "routingServerForHost:", a3));
  v4 = v3 != 0;
  objc_release(v3);
  return v4;
}