// -[DLWDispatchUDPSocket .cxx_destruct] @ 0x10002213c size=0x5c
void __cdecl -[DLWDispatchUDPSocket .cxx_destruct](DLWDispatchUDPSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_writeSource, 0);
  objc_storeStrong((id *)&self->_readSource, 0);
  objc_storeStrong((id *)&self->_localAddress, 0);
  objc_storeStrong((id *)&self->_remoteAddress, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_destroyWeak((id *)&self->_delegate);
}