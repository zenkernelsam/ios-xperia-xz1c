// -[DLWProxyTunnel createListeners] @ 0x1000b0ed8 size=0x70
void __cdecl -[DLWProxyTunnel createListeners](DLWProxyTunnel *self, SEL a2)
{
  NSMutableSet *v3; // x20
  void *v4; // x21

  -[DLWProxyTunnel calcelTimer](self, "calcelTimer");
  -[DLWProxyTunnel removeAllSockets](self, "removeAllSockets");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel closingSockets](self, "closingSockets"));
  v4 = -[NSMutableSet count](v3, "count");
  objc_release(v3);
  if ( v4 )
    -[DLWProxyTunnel setPendingCreateListeners:](self, "setPendingCreateListeners:", 1);
  else
    -[DLWProxyTunnel bindListeners](self, "bindListeners");
}