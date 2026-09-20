// -[DLWFallbackTestContext init] @ 0x1001636b8
DLWFallbackTestContext *__cdecl -[DLWFallbackTestContext init](DLWFallbackTestContext *self, SEL a2)
{
  __int64 v2; // x1
  DLWFallbackTestContext *v3; // x19
  __int64 v4; // x0
  NSMutableArray *mutableServers; // x8
  __int64 v6; // x1
  __int64 v7; // x0
  NSMutableDictionary *itemsByServerId; // x8
  objc_super v10; // [xsp+0h] [xbp-20h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWFallbackTestContext;
  v3 = -[DLWFallbackTestContext init](&v10, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v2);
    mutableServers = v3->_mutableServers;
    v3->_mutableServers = (NSMutableArray *)v4;
    objc_release(mutableServers);
    v7 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v6);
    itemsByServerId = v3->_itemsByServerId;
    v3->_itemsByServerId = (NSMutableDictionary *)v7;
    objc_release(itemsByServerId);
  }
  return v3;
}
