// -[GCDSSLFragment generateSegmentWithLength:] @ 0x10023683c
unsigned __int16 __cdecl -[GCDSSLFragment generateSegmentWithLength:](
        GCDSSLFragment *self,
        SEL a2,
        unsigned __int16 a3)
{
  unsigned int offset; // w8
  bool v5; // cf
  unsigned __int16 v6; // w8
  unsigned int max; // w8

  if ( self->_type == 1 )
  {
    offset = self->_offset;
    v5 = a3 >= offset;
    v6 = a3 - offset;
    if ( v5 )
      a3 = v6;
    else
      a3 = 0;
  }
  max = self->_config.length.max;
  if ( max <= a3 )
    *(_DWORD *)&a3 = self->_config.length.min + arc4random_uniform(max - self->_config.length.min);
  self->_offset += a3;
  return a3;
}
