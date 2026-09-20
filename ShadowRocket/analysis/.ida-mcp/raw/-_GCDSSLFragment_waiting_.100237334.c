// -[GCDSSLFragment waiting] @ 0x100237334
bool __cdecl -[GCDSSLFragment waiting](GCDSSLFragment *self, SEL a2)
{
  return self->_written < (unsigned int)self->_length;
}
