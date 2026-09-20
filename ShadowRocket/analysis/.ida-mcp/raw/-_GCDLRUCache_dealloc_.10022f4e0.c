// -[GCDLRUCache dealloc] @ 0x10022f4e0
void __cdecl -[GCDLRUCache dealloc](GCDLRUCache *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[_GCDLinkedMap removeAll](self->_lru, "removeAll");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___GCDLRUCache;
  -[GCDLRUCache dealloc](&v3, "dealloc");
}
