// -[DLWHTTPMessage setupHTTPParser] @ 0x10003982c
void __cdecl -[DLWHTTPMessage setupHTTPParser](DLWHTTPMessage *self, SEL a2)
{
  __int64 v3; // x1

  if ( self->_isRequest )
    v3 = 1;
  else
    v3 = 2;
  llhttp_init(&self->_parser, v3, &off_100719328);
  self->_parser.data = self;
}
