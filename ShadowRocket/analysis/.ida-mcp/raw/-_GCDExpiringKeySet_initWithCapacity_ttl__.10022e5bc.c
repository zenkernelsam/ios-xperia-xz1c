// -[GCDExpiringKeySet initWithCapacity:ttl:] @ 0x10022e5bc
GCDExpiringKeySet *__cdecl -[GCDExpiringKeySet initWithCapacity:ttl:](
        GCDExpiringKeySet *self,
        SEL a2,
        unsigned __int64 a3,
        double a4)
{
  GCDExpiringKeySet *v6; // x20
  _GCDLinkedMap *v7; // x0
  _GCDLinkedMap *map; // x8
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___GCDExpiringKeySet;
  v6 = -[GCDExpiringKeySet init](&v10, "init");
  if ( v6 )
  {
    v7 = +[_GCDLinkedMap new](&OBJC_CLASS____GCDLinkedMap, "new");
    map = v6->_map;
    v6->_map = v7;
    objc_release(map);
    v6->_countLimit = a3;
    v6->_ttl = a4;
  }
  return v6;
}
