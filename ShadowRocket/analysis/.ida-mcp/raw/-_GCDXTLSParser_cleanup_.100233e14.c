// -[GCDXTLSParser cleanup] @ 0x100233e14
void __cdecl -[GCDXTLSParser cleanup](GCDXTLSParser *self, SEL a2)
{
  GCDAsyncSocketPreBuffer *paddingBuffer; // x0
  GCDAsyncSocketPreBuffer *v4; // x0
  ssl_record_context_s *reader; // x0
  ssl_record_context_s *writer; // x0

  paddingBuffer = self->_paddingBuffer;
  if ( paddingBuffer )
  {
    -[GCDAsyncSocketPreBuffer reset](paddingBuffer, "reset");
    v4 = self->_paddingBuffer;
    self->_paddingBuffer = 0;
    objc_release(v4);
  }
  reader = self->_reader;
  if ( reader )
  {
    free(reader);
    self->_reader = 0;
  }
  writer = self->_writer;
  if ( writer )
  {
    free(writer);
    self->_writer = 0;
  }
}
