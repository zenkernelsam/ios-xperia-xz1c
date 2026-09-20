// -[DLWProxyTunnel .cxx_destruct] @ 0x1000b1fdc size=0x90
void __cdecl -[DLWProxyTunnel .cxx_destruct](DLWProxyTunnel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_proxyShareSocks5CredentialToken, 0);
  objc_storeStrong((id *)&self->_proxyShareCredentialToken, 0);
  objc_storeStrong((id *)&self->_proxySharePassword, 0);
  objc_storeStrong((id *)&self->_proxyShareUser, 0);
  objc_storeStrong((id *)&self->_clients, 0);
  objc_storeStrong((id *)&self->_closingSockets, 0);
  objc_storeStrong((id *)&self->_sockets, 0);
  objc_storeStrong((id *)&self->_streams, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}