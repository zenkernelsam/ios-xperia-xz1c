// -[GCDXTLSParser writePaddingData] @ 0x100234e8c
signed __int64 __cdecl -[GCDXTLSParser writePaddingData](GCDXTLSParser *self, SEL a2)
{
  ssl_record_context_s *writer; // x20
  signed __int64 result; // x0
  GCDAsyncSocketPreBuffer *paddingBuffer; // x0

  writer = self->_writer;
  if ( self->_version == 1 || writer == 0 || self->_reader == 0 )
    return 0;
  result = (signed __int64)self->_paddingBuffer;
  if ( result )
  {
    if ( objc_msgSend((id)result, "availableBytes") )
      -[GCDXTLSParser writeSocketPaddingBuffer](self, "writeSocketPaddingBuffer");
    else
      -[GCDXTLSParser setResult:](self, "setResult:", 0);
    result = -[GCDAsyncSocketPreBuffer availableBytes](self->_paddingBuffer, "availableBytes");
    if ( !result )
    {
      if ( HIBYTE(writer[1].var7) )
      {
        -[GCDAsyncSocketPreBuffer reset](self->_paddingBuffer, "reset");
        paddingBuffer = self->_paddingBuffer;
        self->_paddingBuffer = 0;
        objc_release(paddingBuffer);
        if ( HIBYTE(writer[1].var7) == 2 )
        {
          *(unsigned __int16 *)((char *)&writer->var5 + 1) = 2;
          return 0;
        }
      }
      return 0;
    }
  }
  return result;
}
