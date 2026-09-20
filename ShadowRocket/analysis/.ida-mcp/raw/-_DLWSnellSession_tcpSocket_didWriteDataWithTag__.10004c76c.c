// -[DLWSnellSession tcpSocket:didWriteDataWithTag:] @ 0x10004c76c size=0x88
void __cdecl -[DLWSnellSession tcpSocket:didWriteDataWithTag:](DLWSnellSession *self, SEL a2, id a3, signed __int64 a4)
{
  DLWSnellWritePacket *v6; // x22
  void *v7; // x20
  DLWMuxSessionDelegate *v8; // x21

  v6 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession currentWrite](self, "currentWrite", a3));
  v7 = (void *)-[DLWSnellWritePacket streamId](v6, "streamId");
  objc_release(v6);
  -[DLWSnellSession setCurrentWrite:](self, "setCurrentWrite:", 0);
  if ( a4 >= 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v8, "muxSession:didWriteDataWithStreamId:", self, v7);
    objc_release(v8);
  }
  -[DLWSnellSession maybeWrite](self, "maybeWrite");
}