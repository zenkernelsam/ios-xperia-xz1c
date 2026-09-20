// -[DLWScriptHttpApi init] @ 0x1000a5600
DLWScriptHttpApi *__cdecl -[DLWScriptHttpApi init](DLWScriptHttpApi *self, SEL a2)
{
  __int64 v2; // x1
  DLWScriptHttpApi *v3; // x19
  __int64 v4; // x0
  NSMutableDictionary *map; // x8
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWScriptHttpApi;
  v3 = -[DLWScriptHttpApi init](&v7, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v2);
    map = v3->_map;
    v3->_map = (NSMutableDictionary *)v4;
    objc_release(map);
  }
  return v3;
}
