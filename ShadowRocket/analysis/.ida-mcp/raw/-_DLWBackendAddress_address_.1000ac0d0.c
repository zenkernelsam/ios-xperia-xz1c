// -[DLWBackendAddress address] @ 0x1000ac0d0
wa_address_s *__cdecl -[DLWBackendAddress address](DLWBackendAddress *self, SEL a2)
{
  wa_address_s *result; // x0

  result = self->_address;
  if ( !result )
  {
    -[DLWBackendAddress parse](self, "parse");
    result = self->_address;
  }
  if ( result->var2 == 3 )
  {
    *(_QWORD *)self->_address = -[NSString UTF8String](self->_host, "UTF8String");
    return self->_address;
  }
  return result;
}
