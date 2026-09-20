// -[DLWMieruSession .cxx_destruct] @ 0x1000a0e94 size=0x108
void __cdecl -[DLWMieruSession .cxx_destruct](DLWMieruSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_trafficPatternPendingWire, 0);
  objc_storeStrong((id *)&self->_trafficPatternWriteTimer, 0);
  objc_storeStrong((id *)&self->_udpRetransmitTimer, 0);
  objc_storeStrong((id *)&self->_trafficPattern, 0);
  objc_storeStrong((id *)&self->_recvCipher, 0);
  objc_storeStrong((id *)&self->_sendCipher, 0);
  objc_storeStrong((id *)&self->_writeQueue, 0);
  objc_storeStrong((id *)&self->_protocolStreams, 0);
  objc_storeStrong((id *)&self->_streams, 0);
  objc_storeStrong((id *)&self->_incomingBuffer, 0);
  objc_storeStrong((id *)&self->_udpSocket, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}