// -[DLWScriptRequest init] @ 0x1000155c8
DLWScriptRequest *__cdecl -[DLWScriptRequest init](DLWScriptRequest *self, SEL a2)
{
  __int64 v2; // x1
  DLWScriptRequest *v3; // x19
  void *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWScriptRequest;
  v3 = -[DLWScriptRequest init](&v6, "init");
  if ( v3 )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v2);
    -[DLWScriptRequest setTasks:](v3, "setTasks:", v4);
    objc_release(v4);
  }
  return v3;
}
