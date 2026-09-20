// -[DLWChainBackend setIsDatagram:] @ 0x10010e208 size=0x10
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWChainBackend setIsDatagram:](DLWChainBackend *self, SEL a2, bool a3)
{
  -[DLWBackend setIsDatagram:](self->_backend, "setIsDatagram:", a3);
}