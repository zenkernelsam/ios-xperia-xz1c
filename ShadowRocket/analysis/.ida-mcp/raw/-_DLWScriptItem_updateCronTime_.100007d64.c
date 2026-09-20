// -[DLWScriptItem updateCronTime] @ 0x100007d64
void __cdecl -[DLWScriptItem updateCronTime](DLWScriptItem *self, SEL a2)
{
  $9C7EE6AF64A5B8557EB201C08673B3E5 *cron; // x20
  double v4; // d0
  DLWLogger *v5; // x20
  NSDate *v6; // x21
  id v7; // x22
  id v8; // x23
  double v9; // d0
  double v10; // d8
  double v11; // d0
  dispatch_time_t v12; // x20
  OS_dispatch_source *v13; // x19

  -[DLWScriptItem setLastActive:](self, "setLastActive:", (double)time(0));
  cron = self->cron;
  -[DLWScriptItem lastActive](self, "lastActive");
  -[DLWScriptItem setNextActive:](self, "setNextActive:", (double)cron_next(cron, (__int64)v4));
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWScriptItem nextActive](self, "nextActive");
    v6 = objc_retainAutoreleasedReturnValue(+[NSDate dateWithTimeIntervalSince1970:](&OBJC_CLASS___NSDate, "dateWithTimeIntervalSince1970:"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSDate commonFormatString](v6, "commonFormatString"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("script cron evaluate next => %@ script => %@"), v7, v8);
    objc_release(v8);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  -[DLWScriptItem nextActive](self, "nextActive");
  v10 = v9;
  -[DLWScriptItem lastActive](self, "lastActive");
  v12 = dispatch_time(0, (__int64)((v10 - v11) * 1000000000.0));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
  dispatch_source_set_timer((dispatch_source_t)v13, v12, 0xFFFFFFFFFFFFFFFFLL, 0x3E8u);
  objc_release(v13);
}
