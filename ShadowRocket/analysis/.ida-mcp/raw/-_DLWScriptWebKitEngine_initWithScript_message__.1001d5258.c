// -[DLWScriptWebKitEngine initWithScript:message:] @ 0x1001d5258
DLWScriptWebKitEngine *__cdecl -[DLWScriptWebKitEngine initWithScript:message:](
        DLWScriptWebKitEngine *self,
        SEL a2,
        id a3,
        id a4)
{
  DLWScriptWebKitEngine *v4; // x19
  void *v5; // x20
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWScriptWebKitEngine;
  v4 = -[DLWScriptEngine initWithScript:message:](&v7, "initWithScript:message:", a3, a4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    -[DLWScriptWebKitEngine setInjectedValues:](v4, "setInjectedValues:", v5);
    objc_release(v5);
  }
  return v4;
}
