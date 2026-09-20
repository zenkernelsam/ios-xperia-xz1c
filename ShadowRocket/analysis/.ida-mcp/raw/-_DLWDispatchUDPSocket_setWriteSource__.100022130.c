// -[DLWDispatchUDPSocket setWriteSource:] @ 0x100022130 size=0xc
void __cdecl -[DLWDispatchUDPSocket setWriteSource:](DLWDispatchUDPSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_writeSource, a3);
}