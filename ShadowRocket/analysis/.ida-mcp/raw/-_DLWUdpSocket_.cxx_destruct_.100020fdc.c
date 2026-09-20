// -[DLWUdpSocket .cxx_destruct] @ 0x100020fdc
void __cdecl -[DLWUdpSocket .cxx_destruct](DLWUdpSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_writeSource, 0);
  objc_storeStrong((id *)&self->_readSource, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_pendingPackets, 0);
  objc_storeStrong((id *)&self->_address, 0);
  objc_storeStrong((id *)&self->_socketId, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
  objc_destroyWeak((id *)&self->delegate);
}
