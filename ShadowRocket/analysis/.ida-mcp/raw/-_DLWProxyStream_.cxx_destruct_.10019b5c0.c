// -[DLWProxyStream .cxx_destruct] @ 0x10019b5c0
void __cdecl -[DLWProxyStream .cxx_destruct](DLWProxyStream *self, SEL a2)
{
  objc_storeStrong((id *)&self->_http2Session, 0);
  objc_storeStrong((id *)&self->_logHandle, 0);
  objc_storeStrong((id *)&self->_local, 0);
  objc_storeStrong((id *)&self->_socks5ConnectData, 0);
  objc_storeStrong((id *)&self->_socks5AuthData, 0);
  objc_storeStrong((id *)&self->_socks5OpenData, 0);
  objc_storeStrong((id *)&self->_socks5Address, 0);
  objc_storeStrong((id *)&self->_relaySockets, 0);
  objc_storeStrong((id *)&self->_udpSocket, 0);
  objc_destroyWeak((id *)&self->_delegate);
}
