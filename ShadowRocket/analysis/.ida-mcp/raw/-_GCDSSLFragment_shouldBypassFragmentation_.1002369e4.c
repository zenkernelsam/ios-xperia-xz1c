// -[GCDSSLFragment shouldBypassFragmentation] @ 0x1002369e4
bool __cdecl -[GCDSSLFragment shouldBypassFragmentation](GCDSSLFragment *self, SEL a2)
{
  unsigned int index; // w8

  index = self->_index;
  return index < self->_config.packets.start || index > self->_config.packets.end;
}
