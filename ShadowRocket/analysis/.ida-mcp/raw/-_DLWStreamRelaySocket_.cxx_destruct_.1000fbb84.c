// -[DLWStreamRelaySocket .cxx_destruct] @ 0x1000fbb84
void __cdecl -[DLWStreamRelaySocket .cxx_destruct](DLWStreamRelaySocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pendingWrites, 0);
  objc_storeStrong((id *)&self->_backend, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}
