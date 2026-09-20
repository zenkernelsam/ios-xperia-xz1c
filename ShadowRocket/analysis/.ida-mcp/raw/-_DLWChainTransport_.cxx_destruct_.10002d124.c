// -[DLWChainTransport .cxx_destruct] @ 0x10002d124
void __cdecl -[DLWChainTransport .cxx_destruct](DLWChainTransport *self, SEL a2)
{
  objc_storeStrong((id *)&self->_currentRead, 0);
  objc_storeStrong((id *)&self->_readQueue, 0);
  objc_storeStrong((id *)&self->_readBuffer, 0);
  objc_storeStrong((id *)&self->_targetTLSSettings, 0);
  objc_destroyWeak((id *)&self->_chainSocket);
  objc_storeStrong((id *)&self->_backend, 0);
  objc_storeStrong((id *)&self->_remoteHost, 0);
  objc_storeStrong((id *)&self->_server, 0);
}
