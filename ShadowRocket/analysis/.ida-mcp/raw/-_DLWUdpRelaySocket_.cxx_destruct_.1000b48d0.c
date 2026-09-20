// -[DLWUdpRelaySocket .cxx_destruct] @ 0x1000b48d0
void __cdecl -[DLWUdpRelaySocket .cxx_destruct](DLWUdpRelaySocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_finalHost, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}
