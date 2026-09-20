// -[GCDSSLFragment isCompleted] @ 0x1002372fc
bool __cdecl -[GCDSSLFragment isCompleted](GCDSSLFragment *self, SEL a2)
{
  unsigned int end; // w8
  unsigned int index; // w9

  end = self->_config.packets.end;
  index = self->_index;
  if ( end < index )
    return 1;
  if ( end == index )
    return self->_written == self->_length;
  return 0;
}
