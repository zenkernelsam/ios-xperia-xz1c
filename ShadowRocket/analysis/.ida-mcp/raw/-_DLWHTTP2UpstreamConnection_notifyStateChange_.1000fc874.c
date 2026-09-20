// -[DLWHTTP2UpstreamConnection notifyStateChange] @ 0x1000fc874
void __cdecl -[DLWHTTP2UpstreamConnection notifyStateChange](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2UpstreamConnectionDelegate *v3; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection delegate](self, "delegate"));
  if ( v3 )
    -[DLWHTTP2UpstreamConnectionDelegate connection:didChangeState:](
      v3,
      "connection:didChangeState:",
      self,
      -[DLWHTTP2UpstreamConnection state](self, "state"));
  objc_release(v3);
}
