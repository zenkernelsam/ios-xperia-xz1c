// -[DLWCloakSession tcpSocket:didWriteDataWithTag:] @ 0x1001774a0 size=0x94
void __cdecl -[DLWCloakSession tcpSocket:didWriteDataWithTag:](DLWCloakSession *self, SEL a2, id a3, signed __int64 a4)
{
  unsigned int v6; // w0
  DLWChainSocket *v7; // x21
  DLWMuxSessionDelegate *v8; // x21

  v6 = -[DLWCloakSession sessionCloseRequested](self, "sessionCloseRequested", a3);
  if ( a4 == 0xFFFFFFFFLL && v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession socket](self, "socket"));
    -[DLWChainSocket disconnect](v7, "disconnect");
    objc_release(v7);
  }
  else if ( a4 >= 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v8, "muxSession:didWriteDataWithStreamId:", self, a4);
    objc_release(v8);
  }
}