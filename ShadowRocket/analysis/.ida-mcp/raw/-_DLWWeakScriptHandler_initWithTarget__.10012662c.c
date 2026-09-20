// -[DLWWeakScriptHandler initWithTarget:] @ 0x10012662c
DLWWeakScriptHandler *__cdecl -[DLWWeakScriptHandler initWithTarget:](DLWWeakScriptHandler *self, SEL a2, id a3)
{
  id v3; // x20
  DLWWeakScriptHandler *v4; // x19
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWWeakScriptHandler;
  v3 = objc_retain(a3);
  v4 = -[DLWWeakScriptHandler init](&v6, "init");
  objc_storeWeak((id *)&v4->_target, v3);
  objc_release(v3);
  return v4;
}
