// -[DLWHTTP2UpstreamConnection simulator:didReceiveHeaders:statusCode:forStreamId:] @ 0x1000fca18
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2UpstreamConnection simulator:didReceiveHeaders:statusCode:forStreamId:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        id a4,
        int a5,
        int a6)
{
  __int64 v6; // x20
  __int64 v7; // x21
  id v9; // x19
  DLWHTTP2UpstreamConnectionDelegate *v10; // x0
  DLWHTTP2UpstreamConnectionDelegate *v11; // x23

  v6 = *(_QWORD *)&a6;
  v7 = *(_QWORD *)&a5;
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection delegate](self, "delegate"));
  v11 = v10;
  if ( v10 )
    -[DLWHTTP2UpstreamConnectionDelegate connection:didReceiveHeaders:statusCode:forStreamId:](
      v10,
      "connection:didReceiveHeaders:statusCode:forStreamId:",
      self,
      v9,
      v7,
      v6);
  objc_release(v11);
  objc_release(v9);
}
