// -[DLWScriptMessage cancelWithoutCallback] @ 0x1001ae164
void __cdecl -[DLWScriptMessage cancelWithoutCallback](DLWScriptMessage *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x21
  NSString *v5; // x22
  DLWScriptEngine *v6; // x20
  NSObject *v7; // x20
  _QWORD block[5]; // [xsp+18h] [xbp-48h] BYREF

  -[DLWScriptMessage setCallbackSuppressed:](self, "setCallbackSuppressed:", 1);
  if ( +[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    if ( !-[DLWScriptMessage finished](self, "finished") )
    {
      if ( byte_100804E10 == 1 )
      {
        v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage uuid](self, "uuid"));
        v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage scriptPath](self, "scriptPath"));
        -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script <%@> cancel without callback => %@"), v4, v5);
        objc_release(v5);
        objc_release(v4);
        objc_release(v3);
      }
      -[DLWScriptMessage setError:](self, "setError:", 2);
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
    -[DLWScriptEngine cancel](v6, "cancel");
    objc_release(v6);
    -[DLWScriptMessage invalidate](self, "invalidate");
  }
  else
  {
    v7 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001AE2D0;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async(v7, block);
    objc_release(v7);
  }
}
