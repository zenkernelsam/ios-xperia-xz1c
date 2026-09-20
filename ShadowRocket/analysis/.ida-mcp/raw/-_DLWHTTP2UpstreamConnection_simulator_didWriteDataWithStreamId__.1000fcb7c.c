// -[DLWHTTP2UpstreamConnection simulator:didWriteDataWithStreamId:] @ 0x1000fcb7c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2UpstreamConnection simulator:didWriteDataWithStreamId:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        int a4)
{
  __int64 v4; // x19
  DLWHTTP2UpstreamConnectionDelegate *v6; // x0
  DLWHTTP2UpstreamConnectionDelegate *v7; // x20

  v4 = *(_QWORD *)&a4;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection delegate](self, "delegate", a3));
  v7 = v6;
  if ( v6 )
    -[DLWHTTP2UpstreamConnectionDelegate connection:didWriteDataWithStreamId:](
      v6,
      "connection:didWriteDataWithStreamId:",
      self,
      v4);
  objc_release(v7);
}
