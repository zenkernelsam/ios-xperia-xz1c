// -[DLWDNSContext init] @ 0x1001c305c
DLWDNSContext *__cdecl -[DLWDNSContext init](DLWDNSContext *self, SEL a2)
{
  DLWDNSContext *v2; // x0
  DLWDNSContext *v3; // x19
  GCDLinkedMap *v4; // x0
  GCDLinkedMap *cacheMap; // x8
  const __CFAllocator *Default; // x0
  __int64 v7; // d0
  objc_super v9; // [xsp+0h] [xbp-20h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWDNSContext;
  v2 = -[DLWDNSContext init](&v9, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->_lock._os_unfair_lock_opaque = 0;
    v4 = -[GCDLinkedMap initWithCapacity:](objc_alloc(&OBJC_CLASS___GCDLinkedMap), "initWithCapacity:", 256);
    cacheMap = v3->_cacheMap;
    v3->_cacheMap = v4;
    objc_release(cacheMap);
    Default = CFAllocatorGetDefault();
    v3->_dummyMap = CFDictionaryCreateMutable(
                      Default,
                      0,
                      &kCFTypeDictionaryKeyCallBacks,
                      &kCFTypeDictionaryValueCallBacks);
    v7 = *(_QWORD *)(sub_100045F34() + 24);
    *(_QWORD *)&v3->_incrementer.range_start = v7;
    v3->_incrementer.current_ip = v7;
    v3->_incrementer.wrapped = 0;
  }
  return v3;
}
