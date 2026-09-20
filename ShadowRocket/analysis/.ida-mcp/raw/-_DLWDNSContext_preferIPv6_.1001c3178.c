// -[DLWDNSContext preferIPv6] @ 0x1001c3178
bool __cdecl -[DLWDNSContext preferIPv6](DLWDNSContext *self, SEL a2)
{
  bool preferIPv6; // w20

  os_unfair_lock_lock(&self->_lock);
  preferIPv6 = self->_preferIPv6;
  os_unfair_lock_unlock(&self->_lock);
  return preferIPv6;
}
