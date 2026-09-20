// -[DLWUDPTunnelSession close] @ 0x10002b00c size=0x38
void __cdecl -[DLWUDPTunnelSession close](DLWUDPTunnelSession *self, SEL a2)
{
  DLWServer *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUDPTunnelSession server](self, "server"));
  -[DLWServer closeUDPSession:](v3, "closeUDPSession:", self);
  objc_release(v3);
}