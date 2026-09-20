// -[DLWDNSCryptSocket .cxx_destruct] @ 0x10007eb7c size=0x108
void __cdecl -[DLWDNSCryptSocket .cxx_destruct](DLWDNSCryptSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_certificateQuery, 0);
  objc_storeStrong((id *)&self->_tcpServer, 0);
  objc_storeStrong((id *)&self->_certificateRefreshTimer, 0);
  objc_storeStrong((id *)&self->_certificateFetchTimer, 0);
  objc_storeStrong((id *)&self->_tcpTimeoutTimer, 0);
  objc_storeStrong((id *)&self->_currentTCPRequest, 0);
  objc_storeStrong((id *)&self->_tcpRequests, 0);
  objc_storeStrong((id *)&self->_pendingQueries, 0);
  objc_storeStrong((id *)&self->_queuedQueries, 0);
  objc_storeStrong((id *)&self->_session, 0);
  objc_storeStrong((id *)&self->_tcpSocket, 0);
  objc_storeStrong((id *)&self->_udpSocket, 0);
}