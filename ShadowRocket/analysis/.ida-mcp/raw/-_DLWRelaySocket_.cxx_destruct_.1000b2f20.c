// -[DLWRelaySocket .cxx_destruct] @ 0x1000b2f20
void __cdecl -[DLWRelaySocket .cxx_destruct](DLWRelaySocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_relay, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_last, 0);
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_udpPacketHeader, 0);
  objc_storeStrong(&self->_socketData, 0);
  objc_storeStrong((id *)&self->_localAddress, 0);
  objc_storeStrong((id *)&self->_connectedAddress, 0);
  objc_storeStrong((id *)&self->_socketId, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
