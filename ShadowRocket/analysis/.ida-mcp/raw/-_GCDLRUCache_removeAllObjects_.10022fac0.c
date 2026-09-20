// -[GCDLRUCache removeAllObjects] @ 0x10022fac0
void __cdecl -[GCDLRUCache removeAllObjects](GCDLRUCache *self, SEL a2)
{
  os_unfair_lock_lock(&self->_lock);
  -[_GCDLinkedMap removeAll](self->_lru, "removeAll");
  os_unfair_lock_unlock(&self->_lock);
}
