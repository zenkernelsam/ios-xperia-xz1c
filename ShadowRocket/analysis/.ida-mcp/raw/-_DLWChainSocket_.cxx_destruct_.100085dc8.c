// -[DLWChainSocket .cxx_destruct] @ 0x100085dc8 size=0x84
void __cdecl -[DLWChainSocket .cxx_destruct](DLWChainSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_chainTransport, 0);
  objc_storeStrong((id *)&self->_sockets, 0);
  objc_storeStrong((id *)&self->_lastDelegate, 0);
  objc_storeStrong((id *)&self->_releaseQueue, 0);
  objc_storeStrong((id *)&self->_lastRemoteHost, 0);
  objc_storeStrong((id *)&self->_lastRemoteAddress, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong(&self->_uuid, 0);
}