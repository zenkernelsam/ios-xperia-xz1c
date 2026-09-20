// -[DLWTrojanBackend setBackend:] @ 0x10013f738 size=0x14
void __cdecl -[DLWTrojanBackend setBackend:](DLWTrojanBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_backend, a3);
}