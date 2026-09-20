// -[GCDXTLSParser writeBytes:length:] @ 0x100235104
signed __int64 __cdecl -[GCDXTLSParser writeBytes:length:](
        GCDXTLSParser *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  if ( !self->_writer )
    return a4;
  if ( self->_version == 1 )
    return -[GCDXTLSParser writeRawWithBytes:length:](self, "writeRawWithBytes:length:", a3, a4);
  return -[GCDXTLSParser writePaddingWithBytes:length:](self, "writePaddingWithBytes:length:", a3, a4);
}
