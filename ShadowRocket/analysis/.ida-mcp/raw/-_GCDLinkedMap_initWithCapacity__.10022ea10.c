// -[GCDLinkedMap initWithCapacity:] @ 0x10022ea10
GCDLinkedMap *__cdecl -[GCDLinkedMap initWithCapacity:](GCDLinkedMap *self, SEL a2, unsigned __int64 a3)
{
  GCDLinkedMap *v4; // x20
  _GCDLinkedMap *v5; // x0
  _GCDLinkedMap *map; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___GCDLinkedMap;
  v4 = -[GCDLinkedMap init](&v8, "init");
  if ( v4 )
  {
    v5 = +[_GCDLinkedMap new](&OBJC_CLASS____GCDLinkedMap, "new");
    map = v4->_map;
    v4->_map = v5;
    objc_release(map);
    v4->_countLimit = a3;
  }
  return v4;
}
