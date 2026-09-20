// -[DLWTailscaleTCPConnection .cxx_destruct] @ 0x10013c3f4
void __cdecl -[DLWTailscaleTCPConnection .cxx_destruct](DLWTailscaleTCPConnection *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pinSHA256, 0);
  objc_storeStrong((id *)&self->_expectedPeerName, 0);
  objc_storeStrong((id *)&self->_pendingWrites, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_host, 0);
}
