// -[DLWMieruSession setIncomingBuffer:] @ 0x1000a0c1c size=0x14
void __cdecl -[DLWMieruSession setIncomingBuffer:](DLWMieruSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_incomingBuffer, a3);
}