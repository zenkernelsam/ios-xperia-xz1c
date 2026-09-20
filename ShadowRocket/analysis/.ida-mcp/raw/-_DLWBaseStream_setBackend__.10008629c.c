// -[DLWBaseStream setBackend:] @ 0x10008629c
void __cdecl -[DLWBaseStream setBackend:](DLWBaseStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_backend, a3);
}
