// -[GCDSSLFragment isTLSHandshake] @ 0x1002372ec
bool __cdecl -[GCDSSLFragment isTLSHandshake](GCDSSLFragment *self, SEL a2)
{
  return self->_config.packets.end == 1;
}
