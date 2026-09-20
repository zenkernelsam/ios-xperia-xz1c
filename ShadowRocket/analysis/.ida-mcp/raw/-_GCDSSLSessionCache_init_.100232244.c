// -[GCDSSLSessionCache init] @ 0x100232244 size=0x90
GCDSSLSessionCache *__cdecl -[GCDSSLSessionCache init](GCDSSLSessionCache *self, SEL a2)
{
  GCDSSLSessionCache *v2; // x0
  GCDSSLSessionCache *v3; // x19
  GCDLinkedMap *v4; // x0
  GCDLinkedMap *lru; // x8
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___GCDSSLSessionCache;
  v2 = -[GCDSSLSessionCache init](&v7, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->_lock._os_unfair_lock_opaque = 0;
    v2->clientContexts = CFDictionaryCreateMutable(
                           0,
                           0,
                           &kCFTypeDictionaryKeyCallBacks,
                           (const CFDictionaryValueCallBacks *)&unk_10071EA78);
    v4 = -[GCDLinkedMap initWithCapacity:](objc_alloc(&OBJC_CLASS___GCDLinkedMap), "initWithCapacity:", 64);
    lru = v3->lru;
    v3->lru = v4;
    objc_release(lru);
  }
  return v3;
}