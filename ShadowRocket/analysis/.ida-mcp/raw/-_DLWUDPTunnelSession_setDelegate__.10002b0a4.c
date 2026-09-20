// -[DLWUDPTunnelSession setDelegate:] @ 0x10002b0a4 size=0xc
void __cdecl -[DLWUDPTunnelSession setDelegate:](DLWUDPTunnelSession *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}