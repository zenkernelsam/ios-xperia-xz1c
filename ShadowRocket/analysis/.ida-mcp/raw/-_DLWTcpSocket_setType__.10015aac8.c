// -[DLWTcpSocket setType:] @ 0x10015aac8
void __cdecl -[DLWTcpSocket setType:](DLWTcpSocket *self, SEL a2, int a3)
{
  self->_type = a3;
  -[DLWTcpSocket updateInnerSocketDNSLookupPolicy](self, "updateInnerSocketDNSLookupPolicy");
}
