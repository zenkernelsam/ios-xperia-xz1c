// -[DLWChainTransport setChainSocket:] @ 0x10002d0c8 size=0xc
void __cdecl -[DLWChainTransport setChainSocket:](DLWChainTransport *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_chainSocket, a3);
}