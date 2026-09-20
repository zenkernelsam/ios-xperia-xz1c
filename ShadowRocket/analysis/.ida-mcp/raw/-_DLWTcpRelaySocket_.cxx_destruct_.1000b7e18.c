// -[DLWTcpRelaySocket .cxx_destruct] @ 0x1000b7e18
void __cdecl -[DLWTcpRelaySocket .cxx_destruct](DLWTcpRelaySocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_udpRelayHost, 0);
  objc_storeStrong((id *)&self->_udpRelaySocket, 0);
  objc_storeStrong((id *)&self->_udpSocket, 0);
  objc_storeStrong((id *)&self->_backend, 0);
  objc_storeStrong((id *)&self->_packets, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}
