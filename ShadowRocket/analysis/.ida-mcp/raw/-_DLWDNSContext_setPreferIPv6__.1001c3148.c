// -[DLWDNSContext setPreferIPv6:] @ 0x1001c3148
void __cdecl -[DLWDNSContext setPreferIPv6:](DLWDNSContext *self, SEL a2, bool a3)
{
  os_unfair_lock_lock(&self->_lock);
  self->_preferIPv6 = a3;
  os_unfair_lock_unlock(&self->_lock);
}
