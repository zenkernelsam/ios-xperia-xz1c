// -[GCDSSLFragment tlsHandshakeIsFinished:] @ 0x100237080
bool __cdecl -[GCDSSLFragment tlsHandshakeIsFinished:](GCDSSLFragment *self, SEL a2, unsigned __int64 *a3)
{
  unsigned __int64 length; // x8

  if ( self->_config.packets.end != 1 )
    return 0;
  length = self->_length;
  if ( self->_type == 2 )
  {
    if ( self->_length )
      return (_DWORD)length == self->_written;
    return 0;
  }
  if ( self->_length && (_DWORD)length == self->_written )
  {
    *a3 = length;
    return 1;
  }
  else
  {
    *a3 = 0;
    return 0;
  }
}
