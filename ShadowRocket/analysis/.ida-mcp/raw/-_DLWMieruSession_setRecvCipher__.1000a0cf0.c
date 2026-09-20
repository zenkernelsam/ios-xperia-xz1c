// -[DLWMieruSession setRecvCipher:] @ 0x1000a0cf0 size=0x14
void __cdecl -[DLWMieruSession setRecvCipher:](DLWMieruSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_recvCipher, a3);
}