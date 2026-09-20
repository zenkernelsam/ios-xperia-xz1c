// -[DLWTcpPing socketDidDisconnect:withError:] @ 0x1001bdb2c
void __cdecl -[DLWTcpPing socketDidDisconnect:withError:](DLWTcpPing *self, SEL a2, id a3, id a4)
{
  GCDAsyncSocket *v5; // x20
  DLWTcpPingDelegate *v6; // x20

  -[DLWTcpPing setFinishedTime:](self, "setFinishedTime:", CFAbsoluteTimeGetCurrent());
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing asyncSocket](self, "asyncSocket"));
  -[GCDAsyncSocket setDelegate:](v5, "setDelegate:", 0);
  objc_release(v5);
  -[DLWTcpPing setAsyncSocket:](self, "setAsyncSocket:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing delegate](self, "delegate"));
  -[DLWTcpPingDelegate tcpPing:didFinishWithSuccess:](v6, "tcpPing:didFinishWithSuccess:", self, 0);
  objc_release(v6);
}
