// -[DLWDispatchUDPSocket setDelegate:] @ 0x1000220bc size=0xc
void __cdecl -[DLWDispatchUDPSocket setDelegate:](DLWDispatchUDPSocket *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}