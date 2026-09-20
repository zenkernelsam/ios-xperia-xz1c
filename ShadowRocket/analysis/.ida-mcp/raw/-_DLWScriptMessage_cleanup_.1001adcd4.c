// -[DLWScriptMessage cleanup] @ 0x1001adcd4
void __cdecl -[DLWScriptMessage cleanup](DLWScriptMessage *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x21
  NSString *v5; // x22
  NSObject *v6; // x20
  _QWORD block[5]; // [xsp+18h] [xbp-48h] BYREF

  if ( +[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage uuid](self, "uuid"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage scriptPath](self, "scriptPath"));
      -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script <%@> cleanup => %@"), v4, v5);
      objc_release(v5);
      objc_release(v4);
      objc_release(v3);
    }
    -[DLWScriptMessage stopTimer](self, "stopTimer");
    if ( -[DLWScriptMessage finished](self, "finished") )
      -[DLWScriptMessage invalidate](self, "invalidate");
    else
      -[DLWScriptMessage finish](self, "finish");
  }
  else
  {
    v6 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001ADE2C;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async(v6, block);
    objc_release(v6);
  }
}
