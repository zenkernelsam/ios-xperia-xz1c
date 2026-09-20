// -[DLWHTTP2ProxyCoordinator sendFrameToClient:] @ 0x1000f80b0
void __cdecl -[DLWHTTP2ProxyCoordinator sendFrameToClient:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2ProxyCoordinatorDelegate *v5; // x0
  DLWHTTP2ProxyCoordinatorDelegate *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
  v6 = v5;
  if ( v5 )
    -[DLWHTTP2ProxyCoordinatorDelegate coordinator:sendFrame:toClient:](
      v5,
      "coordinator:sendFrame:toClient:",
      self,
      v4,
      1);
  objc_release(v6);
  objc_release(v4);
}
