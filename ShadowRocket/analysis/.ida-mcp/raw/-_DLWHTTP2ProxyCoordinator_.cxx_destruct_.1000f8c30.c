// -[DLWHTTP2ProxyCoordinator .cxx_destruct] @ 0x1000f8c30
void __cdecl -[DLWHTTP2ProxyCoordinator .cxx_destruct](DLWHTTP2ProxyCoordinator *self, SEL a2)
{
  objc_storeStrong((id *)&self->_sentHTTP1Requests, 0);
  objc_storeStrong((id *)&self->_connectedHTTP1Streams, 0);
  objc_storeStrong((id *)&self->_activeResponses, 0);
  objc_storeStrong((id *)&self->_activeRequests, 0);
  objc_storeStrong((id *)&self->_pendingRequests, 0);
  objc_storeStrong((id *)&self->_remoteStreamIds, 0);
  objc_storeStrong((id *)&self->_upstreamConnection, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_destroyWeak((id *)&self->_delegate);
}
