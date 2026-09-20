// -[DLWScriptTimerTask dealloc] @ 0x1001c40c0
void __cdecl -[DLWScriptTimerTask dealloc](DLWScriptTimerTask *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWScriptTimerTask cancelTimer](self, "cancelTimer");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWScriptTimerTask;
  -[DLWScriptTimerTask dealloc](&v3, "dealloc");
}
