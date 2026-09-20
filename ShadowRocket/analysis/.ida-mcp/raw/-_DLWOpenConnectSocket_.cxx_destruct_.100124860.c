// -[DLWOpenConnectSocket .cxx_destruct] @ 0x100124860
void __cdecl -[DLWOpenConnectSocket .cxx_destruct](DLWOpenConnectSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_dtlsKeepaliveTimer, 0);
  objc_storeStrong((id *)&self->_dtlsDpdTimer, 0);
  objc_storeStrong((id *)&self->_dtlsSocket, 0);
  objc_storeStrong((id *)&self->_dtlsMasterSecret, 0);
  objc_storeStrong((id *)&self->_cipherSuite, 0);
  objc_storeStrong((id *)&self->_dtlsSessionID, 0);
  objc_storeStrong((id *)&self->_authCookies, 0);
  objc_storeStrong((id *)&self->_authPath, 0);
  objc_storeStrong((id *)&self->_sessionToken, 0);
  objc_storeStrong((id *)&self->_configHash, 0);
  objc_storeStrong((id *)&self->_groupAlias, 0);
  objc_storeStrong((id *)&self->_tunnelGroup, 0);
  objc_storeStrong((id *)&self->_httpResponse, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_dpdTimer, 0);
  objc_storeStrong((id *)&self->_keepaliveTimer, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
}
