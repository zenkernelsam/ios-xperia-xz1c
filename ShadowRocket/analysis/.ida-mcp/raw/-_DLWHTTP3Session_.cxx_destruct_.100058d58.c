// -[DLWHTTP3Session .cxx_destruct] @ 0x100058d58 size=0xa4
void __cdecl -[DLWHTTP3Session .cxx_destruct](DLWHTTP3Session *self, SEL a2)
{
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_adjustTimer, 0);
  objc_storeStrong((id *)&self->_flushTimer, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
  objc_storeStrong((id *)&self->ackQueue, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
}