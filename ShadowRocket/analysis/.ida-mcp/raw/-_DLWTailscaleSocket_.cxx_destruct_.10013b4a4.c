// -[DLWTailscaleSocket .cxx_destruct] @ 0x10013b4a4
void __cdecl -[DLWTailscaleSocket .cxx_destruct](DLWTailscaleSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_magicDNSRecords, 0);
  objc_storeStrong((id *)&self->_registerFollowupTimer, 0);
  objc_storeStrong((id *)&self->_controlWatchdogTimer, 0);
  objc_storeStrong((id *)&self->_controlReconnectTimer, 0);
  objc_storeStrong((id *)&self->_tickTimer, 0);
  objc_storeStrong((id *)&self->_tcpConnections, 0);
  objc_storeStrong((id *)&self->_retainedServer, 0);
  objc_storeStrong((id *)&self->_exitNode, 0);
  objc_storeStrong((id *)&self->_controlURL, 0);
  objc_storeStrong((id *)&self->_authKey, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_udp6ReadSource, 0);
  objc_storeStrong((id *)&self->_udp4ReadSource, 0);
  objc_storeStrong((id *)&self->_retiredSubnetRouteSnapshots, 0);
  objc_storeStrong((id *)&self->_registerFollowupURL, 0);
  objc_storeStrong((id *)&self->_authURL, 0);
  objc_storeStrong((id *)&self->_resolvedExitNodeID, 0);
  objc_storeStrong((id *)&self->_onDemandRequests, 0);
  objc_storeStrong((id *)&self->_onDemandPackets, 0);
  objc_storeStrong((id *)&self->_pendingCloseReasonAfterH2, 0);
  objc_release(self->_mapStream.response_body);
  objc_release(self->_mapStream.request_body);
  objc_release(self->_registerStream.response_body);
  objc_release(self->_registerStream.request_body);
  objc_storeStrong((id *)&self->_controlPlaintextBuffer, 0);
  objc_storeStrong((id *)&self->_controlHTTPBuffer, 0);
  objc_storeStrong((id *)&self->_udpReadBuffer, 0);
  objc_storeStrong((id *)&self->_controlConnection, 0);
  objc_storeStrong((id *)&self->_controlAuthority, 0);
  objc_storeStrong((id *)&self->_controlScheme, 0);
  objc_storeStrong((id *)&self->_controlHost, 0);
}
