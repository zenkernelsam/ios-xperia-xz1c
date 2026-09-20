// -[DLWBackend setHost:] @ 0x1000aca8c size=0x8
void __cdecl -[DLWBackend setHost:](DLWBackend *self, SEL a2, id a3)
{
  -[DLWBackendAddress setHost:](self->_endpoint, "setHost:", a3);
}