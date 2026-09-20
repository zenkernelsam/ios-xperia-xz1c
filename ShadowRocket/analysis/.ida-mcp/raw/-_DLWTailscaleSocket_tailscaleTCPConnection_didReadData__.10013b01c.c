// -[DLWTailscaleSocket tailscaleTCPConnection:didReadData:] @ 0x10013b01c
void __cdecl -[DLWTailscaleSocket tailscaleTCPConnection:didReadData:](DLWTailscaleSocket *self, SEL a2, id a3, id a4)
{
  DLWTailscaleTCPConnection *v6; // x19
  id v7; // x21
  tailscale_client *tc; // x22
  int v9; // w23
  void *v10; // x24

  v6 = (DLWTailscaleTCPConnection *)objc_retain(a3);
  v7 = objc_retain(a4);
  if ( self->_controlConnection == v6 )
  {
    -[DLWTailscaleSocket processControlConnectionData:](self, "processControlConnectionData:", v7);
  }
  else
  {
    tc = self->_tc;
    if ( tc )
    {
      v9 = -[DLWTailscaleTCPConnection connId](v6, "connId");
      v10 = objc_msgSend(objc_retainAutorelease(v7), "bytes");
      objc_msgSend(v7, "length");
      tailscale_client_recv_tcp_ex((int)tc, v9, v10);
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    }
  }
  objc_release(v7);
  objc_release(v6);
}
