// -[GCDLRUCache initWithCapacity:ageLimit:] @ 0x10022f420
GCDLRUCache *__cdecl -[GCDLRUCache initWithCapacity:ageLimit:](
        GCDLRUCache *self,
        SEL a2,
        unsigned __int64 a3,
        double a4)
{
  GCDLRUCache *v6; // x0
  GCDLRUCache *v7; // x19
  _GCDLinkedMap *v8; // x0
  _GCDLinkedMap *lru; // x8
  dispatch_queue_t v10; // x0
  OS_dispatch_queue *queue; // x8
  objc_super v13; // [xsp+0h] [xbp-30h] BYREF

  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___GCDLRUCache;
  v6 = -[GCDLRUCache init](&v13, "init");
  v7 = v6;
  if ( v6 )
  {
    v6->_lock._os_unfair_lock_opaque = 0;
    v8 = +[_GCDLinkedMap new](&OBJC_CLASS____GCDLinkedMap, "new");
    lru = v7->_lru;
    v7->_lru = v8;
    objc_release(lru);
    v7->_countLimit = a3;
    v7->_autoTrimInterval = 5.0;
    v7->_ageLimit = a4;
    if ( a4 != 1.79769313e308 )
    {
      v10 = dispatch_queue_create("GCDLRUCache.queue", 0);
      queue = v7->_queue;
      v7->_queue = (OS_dispatch_queue *)v10;
      objc_release(queue);
      -[GCDLRUCache _trimRecursively](v7, "_trimRecursively");
    }
  }
  return v7;
}
