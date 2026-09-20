// -[DLWScriptContext init] @ 0x1001b1e44
DLWScriptContext *__cdecl -[DLWScriptContext init](DLWScriptContext *self, SEL a2)
{
  DLWScriptContext *v2; // x19
  id v3; // x20
  NSOperationQueue *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWScriptContext;
  v2 = -[DLWScriptContext init](&v6, "init");
  if ( v2 )
  {
    v3 = objc_alloc_init((Class)&OBJC_CLASS___NSOperationQueue);
    -[DLWScriptContext setOperationQueue:](v2, "setOperationQueue:", v3);
    objc_release(v3);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext operationQueue](v2, "operationQueue"));
    -[NSOperationQueue setMaxConcurrentOperationCount:](v4, "setMaxConcurrentOperationCount:", 1);
    objc_release(v4);
  }
  return v2;
}
