// -[DLWMieruSession setSendCipher:] @ 0x1000a0ccc size=0x14
void __cdecl -[DLWMieruSession setSendCipher:](DLWMieruSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_sendCipher, a3);
}