// -[DLWHijackDnsSet init] @ 0x10008633c
DLWHijackDnsSet *__cdecl -[DLWHijackDnsSet init](DLWHijackDnsSet *self, SEL a2)
{
  __int64 v2; // x1
  DLWHijackDnsSet *v3; // x19
  __int64 v4; // x0
  NSMutableIndexSet *set; // x8
  __int64 v6; // x1
  __int64 v7; // x0
  NSMutableDictionary *map; // x8
  objc_super v10; // [xsp+0h] [xbp-20h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWHijackDnsSet;
  v3 = -[DLWHijackDnsSet init](&v10, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v2);
    set = v3->_set;
    v3->_set = (NSMutableIndexSet *)v4;
    objc_release(set);
    v7 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v6);
    map = v3->_map;
    v3->_map = (NSMutableDictionary *)v7;
    objc_release(map);
  }
  return v3;
}
