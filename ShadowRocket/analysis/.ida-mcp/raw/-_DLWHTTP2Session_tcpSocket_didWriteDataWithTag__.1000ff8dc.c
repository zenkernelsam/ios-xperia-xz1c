// -[DLWHTTP2Session tcpSocket:didWriteDataWithTag:] @ 0x1000ff8dc size=0x98
void __cdecl -[DLWHTTP2Session tcpSocket:didWriteDataWithTag:](DLWHTTP2Session *self, SEL a2, id a3, signed __int64 a4)
{
  DLWMuxSessionDelegate *v6; // x21

  if ( !-[DLWHTTPSession closed](self, "closed", a3) && self->session )
  {
    -[DLWHTTP2Session setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    if ( a4 >= 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
        v6,
        "muxSession:didWriteDataWithStreamId:",
        self,
        a4);
      objc_release(v6);
    }
    -[DLWHTTP2Session flushEgress](self, "flushEgress");
    -[DLWHTTP2Session continueRead](self, "continueRead");
  }
}