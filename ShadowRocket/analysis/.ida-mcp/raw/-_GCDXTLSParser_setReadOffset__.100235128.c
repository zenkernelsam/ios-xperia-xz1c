// -[GCDXTLSParser setReadOffset:] @ 0x100235128
void __cdecl -[GCDXTLSParser setReadOffset:](GCDXTLSParser *self, SEL a2, unsigned int a3)
{
  ssl_record_context_s *reader; // x8

  reader = self->_reader;
  if ( reader )
    *(unsigned __int16 *)((char *)&reader->var6 + 1) = a3;
}
