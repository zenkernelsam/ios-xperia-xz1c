// -[DLWAnyTLSSession tcpSocket:didWriteDataWithTag:] @ 0x10004b360 size=0x15c
void __cdecl -[DLWAnyTLSSession tcpSocket:didWriteDataWithTag:](
        DLWAnyTLSSession *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  id v6; // x19
  unsigned int flags; // w10
  DLWMuxSessionDelegate *v8; // x22
  unsigned int v9; // w9
  DLWServer *v10; // x21
  __int64 v11; // x21
  unsigned int v12; // w10

  v6 = objc_retain(a3);
  if ( a4 >= 1 )
  {
    flags = self->flags;
    self->flags = flags | 0x10;
    if ( (flags & 0x20) != 0 )
    {
      self->flags = flags & 0xFFFFFFCF | 0x10;
      -[DLWAnyTLSSession handshakeQueueStreams](self, "handshakeQueueStreams");
    }
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v8, "muxSession:didWriteDataWithStreamId:", self, a4);
    goto LABEL_5;
  }
  if ( a4 < 0 )
  {
    v11 = (unsigned int)-(int)a4;
    v12 = self->flags;
    self->flags = v12 | 0x10;
    if ( (v12 & 0x200) != 0 )
    {
      self->flags = v12 & 0xFFFFFC6F | 0x10;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didFinishClosingStreamId:](
        v8,
        "muxSession:didFinishClosingStreamId:",
        self,
        v11);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didHandshakeWithStreamId:](
        v8,
        "muxSession:didHandshakeWithStreamId:",
        self,
        v11);
    }
LABEL_5:
    objc_release(v8);
    -[DLWAnyTLSSession maybeDequeueWrite](self, "maybeDequeueWrite");
    goto LABEL_6;
  }
  v9 = self->flags;
  if ( (v9 & 1) == 0 )
  {
    self->flags = v9 | 1;
    -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    -[DLWServer setFails:](v10, "setFails:", 0);
    objc_release(v10);
    -[DLWAnyTLSSession handshakeQueueStreams](self, "handshakeQueueStreams");
  }
LABEL_6:
  objc_release(v6);
}