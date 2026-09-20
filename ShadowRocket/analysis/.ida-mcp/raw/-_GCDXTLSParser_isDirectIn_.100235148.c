// -[GCDXTLSParser isDirectIn] @ 0x100235148
bool __cdecl -[GCDXTLSParser isDirectIn](GCDXTLSParser *self, SEL a2)
{
  ssl_record_context_s *reader; // x8

  reader = self->_reader;
  return reader && *(unsigned __int16 *)((char *)&reader->var5 + 1) != 0;
}
