// -[DLWScriptMessage invalidate] @ 0x1001ad8c0
void __cdecl -[DLWScriptMessage invalidate](DLWScriptMessage *self, SEL a2)
{
  bool *p_invalidated; // x8
  unsigned __int8 v4; // w10
  DLWScriptEngine *v5; // x20
  id v6; // x19
  NSObject *v7; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( +[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    p_invalidated = &self->_invalidated;
    do
      v4 = __ldaxr((unsigned __int8 *)p_invalidated);
    while ( __stlxr(1u, (unsigned __int8 *)p_invalidated) );
    if ( (v4 & 1) == 0 )
    {
      -[DLWScriptMessage stopTimer](self, "stopTimer");
      -[DLWScriptMessage setDone:](self, "setDone:", 0);
      -[DLWScriptMessage setQueue:](self, "setQueue:", 0);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
      -[DLWScriptMessage setEngine:](self, "setEngine:", 0);
      if ( v5 )
      {
        -[DLWScriptEngine setMessage:](v5, "setMessage:", 0);
        -[DLWScriptEngine invalidate](v5, "invalidate");
        if ( !-[DLWScriptEngine isWebView](v5, "isWebView") )
        {
          v6 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessageManager sharedManager](&OBJC_CLASS___DLWScriptMessageManager, "sharedManager"));
          objc_msgSend(v6, "executeNextTaskIfNeeded");
          objc_release(v6);
        }
      }
      objc_release(v5);
    }
  }
  else
  {
    v7 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001ADA04;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async(v7, block);
    objc_release(v7);
  }
}
