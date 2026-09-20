// -[DLWBackendAddress setPort:] @ 0x1000ac064
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWBackendAddress setPort:](DLWBackendAddress *self, SEL a2, unsigned __int16 a3)
{
  wa_address_s *address; // x0

  if ( self->_port != a3 )
  {
    self->_port = a3;
    address = self->_address;
    if ( address )
      sub_1000C1B9C(address, a3);
  }
}
