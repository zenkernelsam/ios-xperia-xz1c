// -[DLWTLSSniffer domain] @ 0x10014d3a0
id __cdecl -[DLWTLSSniffer domain](DLWTLSSniffer *self, SEL a2)
{
  tls_record_s *record; // x8
  NSString *domain; // x0
  NSString *v5; // x0
  NSString *v6; // x8

  record = self->record;
  if ( !record->var10 )
    return objc_autoreleaseReturnValue(0);
  domain = self->_domain;
  if ( !domain )
  {
    if ( record->var13 )
    {
      v5 = (NSString *)objc_msgSend(
                         objc_alloc((Class)&OBJC_CLASS___NSString),
                         "initWithBytesNoCopy:length:encoding:freeWhenDone:",
                         self->record->var13,
                         self->record->var5,
                         4,
                         1);
      v6 = self->_domain;
      self->_domain = v5;
      objc_release(v6);
      self->record->var13 = 0;
      domain = self->_domain;
    }
  }
  return objc_autoreleaseReturnValue(objc_retain(domain));
}
