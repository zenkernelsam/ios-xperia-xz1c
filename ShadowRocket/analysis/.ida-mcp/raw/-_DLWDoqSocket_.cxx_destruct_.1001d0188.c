// -[DLWDoqSocket .cxx_destruct] @ 0x1001d0188 size=0xe0
void __cdecl -[DLWDoqSocket .cxx_destruct](DLWDoqSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_writeSource, 0);
  objc_storeStrong((id *)&self->_readSource, 0);
  objc_storeStrong((id *)&self->_handshakeTimer, 0);
  objc_storeStrong((id *)&self->_flushTimer, 0);
  objc_storeStrong((id *)&self->_relay, 0);
  objc_storeStrong((id *)&self->_remoteAddress, 0);
  objc_storeStrong((id *)&self->_localAddress, 0);
  objc_storeStrong((id *)&self->pendings, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
}