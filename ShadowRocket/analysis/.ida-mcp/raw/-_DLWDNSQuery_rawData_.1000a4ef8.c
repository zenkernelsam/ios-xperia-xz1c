// -[DLWDNSQuery rawData] @ 0x1000a4ef8
id __cdecl -[DLWDNSQuery rawData](DLWDNSQuery *self, SEL a2)
{
  ++self->_count;
  return objc_retainAutoreleaseReturnValue(self->_payload);
}
