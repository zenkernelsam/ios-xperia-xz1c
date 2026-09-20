// -[DLWScriptScheduler init] @ 0x1001c41c8
DLWScriptScheduler *__cdecl -[DLWScriptScheduler init](DLWScriptScheduler *self, SEL a2)
{
  DLWScriptScheduler *v2; // x19
  void *v3; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWScriptScheduler;
  v2 = -[DLWScriptScheduler init](&v5, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    -[DLWScriptScheduler setTasks:](v2, "setTasks:", v3);
    objc_release(v3);
  }
  return v2;
}
