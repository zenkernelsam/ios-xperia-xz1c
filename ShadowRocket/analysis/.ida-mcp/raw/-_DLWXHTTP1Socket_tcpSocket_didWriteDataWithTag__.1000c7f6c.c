// -[DLWXHTTP1Socket tcpSocket:didWriteDataWithTag:] @ 0x1000c7f6c
void __cdecl -[DLWXHTTP1Socket tcpSocket:didWriteDataWithTag:](DLWXHTTP1Socket *self, SEL a2, id a3, signed __int64 a4)
{
  DLWXHTTPSession *v5; // x20
  DLWMuxSessionDelegate *v6; // x21
  DLWXHTTPSession *v7; // x22

  if ( a4 == 3 && !-[DLWXHTTPSocket closed](self, "closed", a3) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v5, "delegate"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
      v6,
      "muxSession:didWriteDataWithStreamId:",
      v7,
      -[DLWXHTTPSocket streamId](self, "streamId"));
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
}
