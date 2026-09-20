// -[DLWTUICSession .cxx_destruct] @ 0x10009b010 size=0x108
void __cdecl -[DLWTUICSession .cxx_destruct](DLWTUICSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_smap, 0);
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_preSocket, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_heartbeatTimer, 0);
  objc_storeStrong((id *)&self->_hopTimer, 0);
  objc_storeStrong((id *)&self->_adjustTimer, 0);
  objc_storeStrong((id *)&self->_flushTimer, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->ackQueue, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
}