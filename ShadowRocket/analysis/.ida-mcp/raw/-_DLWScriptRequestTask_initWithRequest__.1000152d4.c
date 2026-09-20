// -[DLWScriptRequestTask initWithRequest:] @ 0x1000152d4
DLWScriptRequestTask *__cdecl -[DLWScriptRequestTask initWithRequest:](DLWScriptRequestTask *self, SEL a2, id a3)
{
  id v4; // x19
  DLWScriptRequestTask *v5; // x0
  DLWScriptRequestTask *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWScriptRequestTask;
  v5 = -[DLWScriptRequestTask init](&v8, "init");
  v6 = v5;
  if ( v5 )
    -[DLWScriptRequestTask setRequest:](v5, "setRequest:", v4);
  objc_release(v4);
  return v6;
}
