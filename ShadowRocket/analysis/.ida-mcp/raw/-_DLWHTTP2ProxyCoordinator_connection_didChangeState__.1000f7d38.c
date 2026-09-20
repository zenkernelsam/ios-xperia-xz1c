// -[DLWHTTP2ProxyCoordinator connection:didChangeState:] @ 0x1000f7d38
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didChangeState:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  id v6; // x19
  DLWHTTP2ProxyCoordinatorDelegate *v7; // x21
  void *v8; // x22

  v6 = objc_retain(a3);
  if ( a4 == 4 )
  {
    -[DLWHTTP2ProxyCoordinator setIsConnected:](self, "setIsConnected:", 1);
    -[DLWHTTP2ProxyCoordinator flushPendingRequests](self, "flushPendingRequests");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
      -[DLWHTTP2ProxyCoordinatorDelegate coordinator:didConnectToHost:port:](
        v7,
        "coordinator:didConnectToHost:port:",
        self,
        v8,
        objc_msgSend(v6, "port"));
      objc_release(v8);
    }
    objc_release(v7);
  }
  objc_release(v6);
}
