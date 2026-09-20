// -[DLWScriptItem evaluateCronScript] @ 0x100007aac
void __cdecl -[DLWScriptItem evaluateCronScript](DLWScriptItem *self, SEL a2)
{
  DLWScriptMessage *v3; // x20
  id v4; // x19
  DLWLogger *v5; // x20
  id v6; // x21
  id v7; // x21
  id v8; // x0
  _QWORD v9[4]; // [xsp+10h] [xbp-50h] BYREF
  id v10; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  if ( !-[DLWScriptItem running](self, "running") )
  {
    if ( byte_100804E10 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("script cron evaluate script => %@"), v6);
      objc_release(v6);
      objc_release(v5);
    }
    -[DLWScriptItem setRunning:](self, "setRunning:", 1);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
    v3 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWScriptMessage, "messageWithName:", v7));
    objc_release(v7);
    v9[0] = _NSConcreteStackBlock;
    v9[1] = 3254779904LL;
    v9[2] = sub_100007C84;
    v9[3] = &unk_1007184A8;
    objc_copyWeak(&v10, &location);
    v8 = objc_unsafeClaimAutoreleasedReturnValue(-[DLWScriptItem evaluateWithRequest:done:](self, "evaluateWithRequest:done:", v3, v9));
    objc_destroyWeak(&v10);
    goto LABEL_7;
  }
  if ( byte_100804E10 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
    -[DLWScriptMessage log:format:](v3, "log:format:", 3, CFSTR("script cron script is running => %@"), v4);
    objc_release(v4);
LABEL_7:
    objc_release(v3);
  }
  objc_destroyWeak(&location);
}
