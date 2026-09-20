// -[DLWDispatchUDPSocket setReadSource:] @ 0x10002211c size=0xc
void __cdecl -[DLWDispatchUDPSocket setReadSource:](DLWDispatchUDPSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_readSource, a3);
}