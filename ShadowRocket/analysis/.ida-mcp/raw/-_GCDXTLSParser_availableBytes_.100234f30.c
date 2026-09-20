// -[GCDXTLSParser availableBytes] @ 0x100234f30
unsigned __int64 __cdecl -[GCDXTLSParser availableBytes](GCDXTLSParser *self, SEL a2)
{
  GCDAsyncSocketPreBuffer *paddingBuffer; // x0

  if ( self->_version != 1 && self->_writer && (paddingBuffer = self->_paddingBuffer) != 0 )
    return -[GCDAsyncSocketPreBuffer availableBytes](paddingBuffer, "availableBytes");
  else
    return 0;
}
