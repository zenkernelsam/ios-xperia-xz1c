// -[DLWBackend setEndpoint:] @ 0x1000ad9ec size=0xc
void __cdecl -[DLWBackend setEndpoint:](DLWBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_endpoint, a3);
}