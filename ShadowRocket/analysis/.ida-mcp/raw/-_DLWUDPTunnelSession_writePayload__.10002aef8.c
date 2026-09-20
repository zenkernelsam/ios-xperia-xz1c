// -[DLWUDPTunnelSession writePayload:] @ 0x10002aef8 size=0x88
void __cdecl -[DLWUDPTunnelSession writePayload:](DLWUDPTunnelSession *self, SEL a2, id a3)
{
  id v4; // x20
  DLWServer *v5; // x21
  NSData *v6; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWUDPTunnelSession server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWUDPTunnelSession address](self, "address"));
  -[DLWServer sendUdpPacket:address:localPort:](
    v5,
    "sendUdpPacket:address:localPort:",
    v4,
    v6,
    -[DLWUDPTunnelSession localPort](self, "localPort"));
  objc_release(v4);
  objc_release(v6);
  objc_release(v5);
}