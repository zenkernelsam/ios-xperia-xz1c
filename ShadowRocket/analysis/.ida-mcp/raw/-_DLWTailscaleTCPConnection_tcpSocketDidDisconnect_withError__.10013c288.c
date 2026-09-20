// -[DLWTailscaleTCPConnection tcpSocketDidDisconnect:withError:] @ 0x10013c288
void __cdecl -[DLWTailscaleTCPConnection tcpSocketDidDisconnect:withError:](
        DLWTailscaleTCPConnection *self,
        SEL a2,
        id a3,
        id a4)
{
  DLWTailscaleTCPConnectionDelegate *v5; // x20
  char v6; // w21
  DLWTailscaleTCPConnectionDelegate *v7; // x20

  -[DLWTailscaleTCPConnection close](self, "close", a3, a4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection delegate](self, "delegate"));
  v6 = objc_opt_respondsToSelector(v5, "tailscaleTCPConnectionDidClose:");
  objc_release(v5);
  if ( (v6 & 1) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection delegate](self, "delegate"));
    -[DLWTailscaleTCPConnectionDelegate tailscaleTCPConnectionDidClose:](v7, "tailscaleTCPConnectionDidClose:", self);
    objc_release(v7);
  }
}
