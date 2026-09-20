// -[DLWTLSSniffer dealloc] @ 0x10014ce5c
void __cdecl -[DLWTLSSniffer dealloc](DLWTLSSniffer *self, SEL a2)
{
  tls_record_s *record; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  record = self->record;
  if ( record )
  {
    if ( record->var13 )
    {
      free(record->var13);
      self->record->var13 = 0;
      record = self->record;
    }
    free(record);
    self->record = 0;
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWTLSSniffer;
  -[DLWTLSSniffer dealloc](&v4, "dealloc");
}
