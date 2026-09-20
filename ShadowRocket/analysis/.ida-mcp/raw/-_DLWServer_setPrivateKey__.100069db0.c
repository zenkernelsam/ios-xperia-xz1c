// -[DLWServer setPrivateKey:] @ 0x100069db0
void __cdecl -[DLWServer setPrivateKey:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_privateKey, a3);
}
