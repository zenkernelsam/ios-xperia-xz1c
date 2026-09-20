// -[DLWXHTTP2Socket tcpSocket:didWriteDataWithTag:] @ 0x1000bef94
void __cdecl -[DLWXHTTP2Socket tcpSocket:didWriteDataWithTag:](DLWXHTTP2Socket *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x20
  DLWXHTTPSession *v7; // x22
  DLWMuxSessionDelegate *v8; // x23
  DLWXHTTPSession *v9; // x24

  v6 = objc_retain(a3);
  if ( self->h2session && !-[DLWXHTTPSocket closed](self, "closed") )
  {
    -[DLWXHTTP2Socket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    if ( a4 >= 1 && !-[DLWXHTTPSocket closed](self, "closed") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v7, "delegate"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v8, "muxSession:didWriteDataWithStreamId:", v9, a4);
      objc_release(v9);
      objc_release(v8);
      objc_release(v7);
    }
    -[DLWXHTTP2Socket flushEgress](self, "flushEgress");
    -[DLWXHTTP2Socket continueRead](self, "continueRead");
  }
  objc_release(v6);
}
