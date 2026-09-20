// -[GCDLRUCache objectEnumerator] @ 0x10022ff38
id __cdecl -[GCDLRUCache objectEnumerator](GCDLRUCache *self, SEL a2)
{
  GCDLinkedMapEnumerator *v3; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = -[GCDLinkedMapEnumerator initWithLinkedMap:isKey:](
         objc_alloc(&OBJC_CLASS___GCDLinkedMapEnumerator),
         "initWithLinkedMap:isKey:",
         self->_lru,
         0);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v3);
}
