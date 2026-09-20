// -[DLWHysteriaSession .cxx_destruct] @ 0x1001a2f9c size=0x158
void __cdecl -[DLWHysteriaSession .cxx_destruct](DLWHysteriaSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_smap, 0);
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_prevSocket, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_handshakeTimer, 0);
  objc_storeStrong((id *)&self->_hopTimer, 0);
  objc_storeStrong((id *)&self->_adjustTimer, 0);
  objc_storeStrong((id *)&self->_flushTimer, 0);
  objc_storeStrong((id *)&self->_downmbps, 0);
  objc_storeStrong((id *)&self->_upmbps, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
  objc_storeStrong((id *)&self->deferredCloseStreamIds, 0);
  objc_storeStrong((id *)&self->pendingDatagram, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->ackQueue, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
}