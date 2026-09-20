// -[DLWSudokuSession .cxx_destruct] @ 0x100116e74 size=0xa4
void __cdecl -[DLWSudokuSession .cxx_destruct](DLWSudokuSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_keepaliveTimer, 0);
  objc_storeStrong((id *)&self->_pendingWrites, 0);
  objc_storeStrong((id *)&self->_closingStreamIds, 0);
  objc_storeStrong((id *)&self->_openedStreamIds, 0);
  objc_storeStrong((id *)&self->_muxIncoming, 0);
  objc_storeStrong((id *)&self->_backend, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}