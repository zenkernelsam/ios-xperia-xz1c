// -[DLWScriptTimerTask initWithScheduler:] @ 0x1001c3de4
DLWScriptTimerTask *__cdecl -[DLWScriptTimerTask initWithScheduler:](DLWScriptTimerTask *self, SEL a2, id a3)
{
  id v4; // x19
  DLWScriptTimerTask *v5; // x0
  DLWScriptTimerTask *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWScriptTimerTask;
  v5 = -[DLWScriptTimerTask init](&v8, "init");
  v6 = v5;
  if ( v5 )
    -[DLWScriptTimerTask setScheduler:](v5, "setScheduler:", v4);
  objc_release(v4);
  return v6;
}
