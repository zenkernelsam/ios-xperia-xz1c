// -[DLWDNSContext removeCacheObjects] @ 0x1001c3938
void __cdecl -[DLWDNSContext removeCacheObjects](DLWDNSContext *self, SEL a2)
{
  os_unfair_lock_lock(&self->_lock);
  -[GCDLinkedMap removeAllObjects](self->_cacheMap, "removeAllObjects");
  os_unfair_lock_unlock(&self->_lock);
}
