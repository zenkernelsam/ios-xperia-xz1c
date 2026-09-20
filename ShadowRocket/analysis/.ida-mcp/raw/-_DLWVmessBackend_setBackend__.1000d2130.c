// -[DLWVmessBackend setBackend:] @ 0x1000d2130 size=0x14
void __cdecl -[DLWVmessBackend setBackend:](DLWVmessBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_backend, a3);
}