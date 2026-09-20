// -[DLWBackendAddress cleanup] @ 0x1000ac120
void __cdecl -[DLWBackendAddress cleanup](DLWBackendAddress *self, SEL a2)
{
  wa_address_s *address; // x0

  address = self->_address;
  if ( address )
  {
    free(address);
    self->_address = 0;
  }
}
