// -[DLWTailscaleTCPConnection tcpSocket:didReadData:withTag:] @ 0x10013c1d4
void __cdecl -[DLWTailscaleTCPConnection tcpSocket:didReadData:withTag:](
        DLWTailscaleTCPConnection *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x19
  DLWTailscaleTCPConnectionDelegate *v7; // x21
  char v8; // w22
  DLWTailscaleTCPConnectionDelegate *v9; // x21
  DLWChainSocket *v10; // x20

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection delegate](self, "delegate"));
  v8 = objc_opt_respondsToSelector(v7, "tailscaleTCPConnection:didReadData:");
  objc_release(v7);
  if ( (v8 & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection delegate](self, "delegate"));
    -[DLWTailscaleTCPConnectionDelegate tailscaleTCPConnection:didReadData:](
      v9,
      "tailscaleTCPConnection:didReadData:",
      self,
      v6);
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
  -[DLWChainSocket readDataWithTimeout:tag:](v10, "readDataWithTimeout:tag:", 0, -1.0);
  objc_release(v10);
  objc_release(v6);
}
