// -[DLWTcpPing setDelegate:] @ 0x1001bdc70
void __cdecl -[DLWTcpPing setDelegate:](DLWTcpPing *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
