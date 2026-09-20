// -[DLWTcpPing socket:didConnectToHost:port:] @ 0x1001bdaa4
void __cdecl -[DLWTcpPing socket:didConnectToHost:port:](DLWTcpPing *self, SEL a2, id a3, id a4, unsigned __int16 a5)
{
  GCDAsyncSocket *v6; // x20
  DLWTcpPingDelegate *v7; // x20

  -[DLWTcpPing setFinishedTime:](self, "setFinishedTime:", CFAbsoluteTimeGetCurrent());
  -[DLWTcpPing setSuccess:](self, "setSuccess:", 1);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing asyncSocket](self, "asyncSocket"));
  -[GCDAsyncSocket setDelegate:](v6, "setDelegate:", 0);
  objc_release(v6);
  -[DLWTcpPing setAsyncSocket:](self, "setAsyncSocket:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing delegate](self, "delegate"));
  -[DLWTcpPingDelegate tcpPing:didFinishWithSuccess:](v7, "tcpPing:didFinishWithSuccess:", self, 1);
  objc_release(v7);
}
