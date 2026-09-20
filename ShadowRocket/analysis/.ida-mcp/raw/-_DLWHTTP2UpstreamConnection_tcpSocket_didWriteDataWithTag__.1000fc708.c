// -[DLWHTTP2UpstreamConnection tcpSocket:didWriteDataWithTag:] @ 0x1000fc708 size=0x44
void __cdecl -[DLWHTTP2UpstreamConnection tcpSocket:didWriteDataWithTag:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWHTTP2UpstreamConnectionDelegate *v5; // x0
  DLWHTTP2UpstreamConnectionDelegate *v6; // x19

  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection delegate](self, "delegate", a3, a4));
  v6 = v5;
  if ( v5 )
    -[DLWHTTP2UpstreamConnectionDelegate connection:didWriteDataWithStreamId:](
      v5,
      "connection:didWriteDataWithStreamId:",
      self,
      0xFFFFFFFFLL);
  objc_release(v6);
}