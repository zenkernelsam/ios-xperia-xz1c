// -[DLWSnellSession setBackend:] @ 0x10004c9d4 size=0x14
void __cdecl -[DLWSnellSession setBackend:](DLWSnellSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_backend, a3);
}