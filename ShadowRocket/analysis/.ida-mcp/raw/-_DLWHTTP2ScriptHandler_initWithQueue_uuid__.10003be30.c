// -[DLWHTTP2ScriptHandler initWithQueue:uuid:] @ 0x10003be30
DLWHTTP2ScriptHandler *__cdecl -[DLWHTTP2ScriptHandler initWithQueue:uuid:](
        DLWHTTP2ScriptHandler *self,
        SEL a2,
        id a3,
        id a4)
{
  id v7; // x19
  id v8; // x22
  DLWHTTP2ScriptHandler *v9; // x0
  DLWHTTP2ScriptHandler *v10; // x23
  objc_super v12; // [xsp+0h] [xbp-40h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWHTTP2ScriptHandler;
  v9 = -[DLWHTTP2ScriptHandler init](&v12, "init");
  v10 = v9;
  if ( v9 )
  {
    objc_storeStrong((id *)&v9->_queue, a3);
    objc_storeStrong((id *)&v10->_uuid, a4);
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}
