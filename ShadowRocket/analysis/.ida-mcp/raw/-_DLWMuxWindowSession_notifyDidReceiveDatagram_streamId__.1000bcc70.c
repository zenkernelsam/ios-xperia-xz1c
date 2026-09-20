// -[DLWMuxWindowSession notifyDidReceiveDatagram:streamId:] @ 0x1000bcc70 size=0x6c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMuxWindowSession notifyDidReceiveDatagram:streamId:](
        DLWMuxWindowSession *self,
        SEL a2,
        id a3,
        unsigned int a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWMuxSessionDelegate *v7; // x0
  DLWMuxSessionDelegate *v8; // x22

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v8 = v7;
  if ( v7 )
    -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
      v7,
      "muxSession:didReadData:withStreamId:",
      self,
      v6,
      v4);
  objc_release(v8);
  objc_release(v6);
}