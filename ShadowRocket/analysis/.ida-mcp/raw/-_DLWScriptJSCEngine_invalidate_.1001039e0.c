// -[DLWScriptJSCEngine invalidate] @ 0x1001039e0
void __cdecl -[DLWScriptJSCEngine invalidate](DLWScriptJSCEngine *self, SEL a2)
{
  JSContext *context; // x0
  JSContext *v4; // x19
  NSObject *v5; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( +[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    if ( self->_context )
    {
      self->_invalidated = 1;
      context = self->_context;
      self->_context = 0;
      v4 = objc_retain(context);
      objc_release(v4);
      sub_10010398C(v4);
      objc_release(v4);
    }
  }
  else
  {
    v5 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100103AB8;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async(v5, block);
    objc_release(v5);
  }
}
