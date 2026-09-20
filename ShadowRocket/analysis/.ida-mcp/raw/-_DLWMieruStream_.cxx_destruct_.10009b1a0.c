// -[DLWMieruStream .cxx_destruct] @ 0x10009b1a0
void __cdecl -[DLWMieruStream .cxx_destruct](DLWMieruStream *self, SEL a2)
{
  objc_storeStrong((id *)&self->_sendBuffer, 0);
  objc_storeStrong((id *)&self->_recvBuffer, 0);
}
