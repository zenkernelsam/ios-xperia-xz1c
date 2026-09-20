// -[DLWBackend setServer:] @ 0x1000ada00 size=0xc
void __cdecl -[DLWBackend setServer:](DLWBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_server, a3);
}