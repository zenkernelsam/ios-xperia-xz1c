// -[GCDLinkedMap init] @ 0x10022e9ac
GCDLinkedMap *__cdecl -[GCDLinkedMap init](GCDLinkedMap *self, SEL a2)
{
  GCDLinkedMap *v2; // x19
  _GCDLinkedMap *v3; // x0
  _GCDLinkedMap *map; // x8
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___GCDLinkedMap;
  v2 = -[GCDLinkedMap init](&v6, "init");
  if ( v2 )
  {
    v3 = +[_GCDLinkedMap new](&OBJC_CLASS____GCDLinkedMap, "new");
    map = v2->_map;
    v2->_map = v3;
    objc_release(map);
  }
  return v2;
}
