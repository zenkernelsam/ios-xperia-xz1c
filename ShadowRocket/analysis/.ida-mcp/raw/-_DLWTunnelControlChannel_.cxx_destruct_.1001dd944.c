// -[DLWTunnelControlChannel .cxx_destruct] @ 0x1001dd944 size=0x48
void __cdecl -[DLWTunnelControlChannel .cxx_destruct](DLWTunnelControlChannel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pendingRequests, 0);
  objc_storeStrong((id *)&self->_address, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}