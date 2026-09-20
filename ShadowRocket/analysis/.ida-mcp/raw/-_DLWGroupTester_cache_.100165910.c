// -[DLWGroupTester cache] @ 0x100165910
GCDLRUCache *__cdecl -[DLWGroupTester cache](DLWGroupTester *self, SEL a2)
{
  GCDLRUCache *cache; // x0
  GCDLRUCache *v4; // x0
  GCDLRUCache *v5; // x8

  cache = self->_cache;
  if ( !cache )
  {
    v4 = -[GCDLRUCache initWithCapacity:](objc_alloc(&OBJC_CLASS___GCDLRUCache), "initWithCapacity:", 128);
    v5 = self->_cache;
    self->_cache = v4;
    objc_release(v5);
    cache = self->_cache;
  }
  return objc_retainAutoreleaseReturnValue(cache);
}
