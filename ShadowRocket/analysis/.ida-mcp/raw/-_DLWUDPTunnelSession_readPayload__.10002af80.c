// -[DLWUDPTunnelSession readPayload:] @ 0x10002af80 size=0x8c
void __cdecl -[DLWUDPTunnelSession readPayload:](DLWUDPTunnelSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWUDPTunnelSessionDelegate *v5; // x21
  char v6; // w22
  DLWUDPTunnelSessionDelegate *v7; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWUDPTunnelSession delegate](self, "delegate"));
  v6 = objc_opt_respondsToSelector(v5, "udpSession:didReceiveData:");
  objc_release(v5);
  if ( (v6 & 1) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWUDPTunnelSession delegate](self, "delegate"));
    -[DLWUDPTunnelSessionDelegate udpSession:didReceiveData:](v7, "udpSession:didReceiveData:", self, v4);
    objc_release(v7);
  }
  objc_release(v4);
}