// -[GCDXTLSParser isDirectOut] @ 0x100235168
bool __cdecl -[GCDXTLSParser isDirectOut](GCDXTLSParser *self, SEL a2)
{
  ssl_record_context_s *writer; // x8

  writer = self->_writer;
  return writer && *(unsigned __int16 *)((char *)&writer->var5 + 1) > 1u;
}
