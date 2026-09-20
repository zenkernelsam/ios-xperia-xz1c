// -[DLWBackend setPort:] @ 0x1000aca9c size=0x8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWBackend setPort:](DLWBackend *self, SEL a2, unsigned __int16 a3)
{
  -[DLWBackendAddress setPort:](self->_endpoint, "setPort:", a3);
}