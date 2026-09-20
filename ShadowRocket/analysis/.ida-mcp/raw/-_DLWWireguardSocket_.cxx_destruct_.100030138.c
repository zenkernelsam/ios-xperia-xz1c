// -[DLWWireguardSocket .cxx_destruct] @ 0x100030138
void __cdecl -[DLWWireguardSocket .cxx_destruct](DLWWireguardSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_handshakeTimer, 0);
  objc_storeStrong((id *)&self->_idleTimer, 0);
  objc_storeStrong((id *)&self->_tickTimer, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->awg, 0);
}
