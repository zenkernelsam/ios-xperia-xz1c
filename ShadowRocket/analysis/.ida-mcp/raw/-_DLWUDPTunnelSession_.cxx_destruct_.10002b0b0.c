// -[DLWUDPTunnelSession .cxx_destruct] @ 0x10002b0b0 size=0x38
void __cdecl -[DLWUDPTunnelSession .cxx_destruct](DLWUDPTunnelSession *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_address, 0);
  objc_storeStrong((id *)&self->_server, 0);
}