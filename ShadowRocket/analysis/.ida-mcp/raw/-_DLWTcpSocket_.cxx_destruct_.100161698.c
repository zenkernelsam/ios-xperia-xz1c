// -[DLWTcpSocket .cxx_destruct] @ 0x100161698
void __cdecl -[DLWTcpSocket .cxx_destruct](DLWTcpSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_nw, 0);
  objc_storeStrong((id *)&self->_tun, 0);
  objc_storeStrong((id *)&self->_mux, 0);
  objc_storeStrong((id *)&self->_quic, 0);
  objc_storeStrong(&self->_finalReleaseRetainer, 0);
  objc_storeStrong((id *)&self->_connectTimer, 0);
  objc_storeStrong(&self->_localUserData, 0);
  objc_storeStrong((id *)&self->_localSocketQueue, 0);
  objc_storeStrong((id *)&self->_localDelegateQueue, 0);
  objc_storeStrong((id *)&self->_lwipSocket, 0);
  objc_storeStrong((id *)&self->_innerSocket, 0);
  objc_storeStrong((id *)&self->_externalDelegate, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->nw_alpn, 0);
}
