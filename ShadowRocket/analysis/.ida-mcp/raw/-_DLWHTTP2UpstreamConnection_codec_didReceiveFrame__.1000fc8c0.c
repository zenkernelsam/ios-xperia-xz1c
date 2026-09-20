// -[DLWHTTP2UpstreamConnection codec:didReceiveFrame:] @ 0x1000fc8c0
void __cdecl -[DLWHTTP2UpstreamConnection codec:didReceiveFrame:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x19
  DLWHTTP2UpstreamConnectionDelegate *v6; // x0
  DLWHTTP2UpstreamConnectionDelegate *v7; // x21

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection delegate](self, "delegate"));
  v7 = v6;
  if ( v6 )
    -[DLWHTTP2UpstreamConnectionDelegate connection:didReceiveFrame:](v6, "connection:didReceiveFrame:", self, v5);
  objc_release(v7);
  objc_release(v5);
}
