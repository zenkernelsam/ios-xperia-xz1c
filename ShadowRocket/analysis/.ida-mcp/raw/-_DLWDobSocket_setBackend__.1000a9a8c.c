// -[DLWDobSocket setBackend:] @ 0x1000a9a8c size=0x14
void __cdecl -[DLWDobSocket setBackend:](DLWDobSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_backend, a3);
}