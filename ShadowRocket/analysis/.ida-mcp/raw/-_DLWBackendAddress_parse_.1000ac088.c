// -[DLWBackendAddress parse] @ 0x1000ac088
void __cdecl -[DLWBackendAddress parse](DLWBackendAddress *self, SEL a2)
{
  if ( !self->_address )
    self->_address = (wa_address_s *)calloc(1u, 0x18u);
  -[NSString UTF8String](self->_host, "UTF8String");
  sub_1000C1AEC(self->_address);
}
