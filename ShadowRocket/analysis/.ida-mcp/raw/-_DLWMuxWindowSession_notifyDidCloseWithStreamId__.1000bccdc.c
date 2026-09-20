// -[DLWMuxWindowSession notifyDidCloseWithStreamId:] @ 0x1000bccdc size=0x50
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMuxWindowSession notifyDidCloseWithStreamId:](DLWMuxWindowSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  DLWMuxSessionDelegate *v5; // x0
  DLWMuxSessionDelegate *v6; // x20

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v6 = v5;
  if ( v5 )
    -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
      v5,
      "muxSession:didDisconnectWithStreamId:",
      self,
      v3);
  objc_release(v6);
}