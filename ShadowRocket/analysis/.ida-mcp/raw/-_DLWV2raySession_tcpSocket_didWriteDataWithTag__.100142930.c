// -[DLWV2raySession tcpSocket:didWriteDataWithTag:] @ 0x100142930 size=0x98
void __cdecl -[DLWV2raySession tcpSocket:didWriteDataWithTag:](DLWV2raySession *self, SEL a2, id a3, signed __int64 a4)
{
  unsigned int v6; // w0
  DLWChainSocket *v7; // x19
  DLWMuxSessionDelegate *v8; // x21

  v6 = -[DLWV2raySession sessionCloseRequested](self, "sessionCloseRequested", a3);
  if ( a4 == -1 && v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
    -[DLWChainSocket disconnect](v7, "disconnect");
    objc_release(v7);
  }
  else
  {
    if ( a4 >= 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
        v8,
        "muxSession:didWriteDataWithStreamId:",
        self,
        a4);
      objc_release(v8);
    }
    -[DLWV2raySession continueRead](self, "continueRead");
  }
}