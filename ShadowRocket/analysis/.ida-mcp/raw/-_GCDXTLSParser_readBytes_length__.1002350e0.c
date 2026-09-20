// -[GCDXTLSParser readBytes:length:] @ 0x1002350e0
signed __int64 __cdecl -[GCDXTLSParser readBytes:length:](GCDXTLSParser *self, SEL a2, char *a3, unsigned __int64 a4)
{
  if ( !self->_reader )
    return a4;
  if ( self->_version == 1 )
    return -[GCDXTLSParser readRawWithBytes:length:](self, "readRawWithBytes:length:", a3, a4);
  return -[GCDXTLSParser readPaddingWithBytes:length:](self, "readPaddingWithBytes:length:", a3, a4);
}
