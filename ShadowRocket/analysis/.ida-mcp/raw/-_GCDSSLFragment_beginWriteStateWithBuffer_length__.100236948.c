// -[GCDSSLFragment beginWriteStateWithBuffer:length:] @ 0x100236948
void __cdecl -[GCDSSLFragment beginWriteStateWithBuffer:length:](
        GCDSSLFragment *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  __int16 v4; // w8

  *(_WORD *)&self->_rewriteRecord = 0;
  if ( self->_config.packets.end == 1 )
  {
    v4 = *(_WORD *)a3;
    self->_tls_header[2] = a3[2];
    *(_WORD *)self->_tls_header = v4;
  }
  ++self->_index;
  self->_length = a4;
  *(_DWORD *)&self->_offset = 0;
}
