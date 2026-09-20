// -[DLWMkcpConnection .cxx_destruct] @ 0x10044e998
void __cdecl -[DLWMkcpConnection .cxx_destruct](DLWMkcpConnection *self, SEL a2)
{
  objc_storeStrong((id *)&self->_sendingWorker, 0);
  objc_storeStrong((id *)&self->_receivingWorker, 0);
  objc_storeStrong((id *)&self->_source, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_connectTimer, 0);
  objc_storeStrong((id *)&self->_buffer, 0);
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_roundTrip, 0);
  objc_storeStrong((id *)&self->_config, 0);
}
