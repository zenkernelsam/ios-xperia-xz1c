// -[DLWXHTTP3Socket .cxx_destruct] @ 0x1001c944c
void __cdecl -[DLWXHTTP3Socket .cxx_destruct](DLWXHTTP3Socket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_map, 0);
  objc_destroyWeak((id *)&self->_parentSocket);
  objc_storeStrong((id *)&self->_downloadSocket, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_adjustTimer, 0);
  objc_storeStrong((id *)&self->_flushTimer, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
  objc_storeStrong((id *)&self->ackQueue, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
}
