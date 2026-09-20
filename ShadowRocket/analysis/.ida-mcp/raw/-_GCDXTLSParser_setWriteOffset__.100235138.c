// -[GCDXTLSParser setWriteOffset:] @ 0x100235138
void __cdecl -[GCDXTLSParser setWriteOffset:](GCDXTLSParser *self, SEL a2, unsigned int a3)
{
  ssl_record_context_s *writer; // x8

  writer = self->_writer;
  if ( writer )
    *(unsigned __int16 *)((char *)&writer->var6 + 1) = a3;
}
