// -[DLWHTTP2UpstreamConnection codec:didCloseWithStreamId:error:] @ 0x1000fc95c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2UpstreamConnection codec:didCloseWithStreamId:error:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        int a4,
        id a5)
{
  __int64 v5; // x20
  id v7; // x19
  DLWHTTP2UpstreamConnectionDelegate *v8; // x0
  DLWHTTP2UpstreamConnectionDelegate *v9; // x22

  v5 = *(_QWORD *)&a4;
  v7 = objc_retain(a5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection delegate](self, "delegate"));
  v9 = v8;
  if ( v8 )
    -[DLWHTTP2UpstreamConnectionDelegate connection:didCloseStreamId:error:](
      v8,
      "connection:didCloseStreamId:error:",
      self,
      v5,
      v7);
  objc_release(v9);
  objc_release(v7);
}
