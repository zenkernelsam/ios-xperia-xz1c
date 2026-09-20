// -[DLWScriptItem runStartWithWakeCheck:] @ 0x100006f34
double __cdecl -[DLWScriptItem runStartWithWakeCheck:](DLWScriptItem *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  OS_dispatch_semaphore *v5; // x21
  time_t v6; // x21
  OS_dispatch_semaphore *v7; // x19
  double v8; // d8
  OS_dispatch_source *v9; // x20
  double v10; // d0
  OS_dispatch_source *v11; // x20
  double v12; // d0
  double v13; // d8
  double v14; // d0
  $9C7EE6AF64A5B8557EB201C08673B3E5 *cron; // x20
  double v16; // d0
  id v17; // x22
  DLWLogger *v18; // x22
  id v19; // x23
  DLWLogger *v20; // x22
  $9C7EE6AF64A5B8557EB201C08673B3E5 *v21; // x20
  double v22; // d0
  double v23; // d0
  double v24; // d8
  double v25; // d0
  dispatch_time_t v26; // x20
  OS_dispatch_source *v27; // x21
  OS_dispatch_source *v28; // x21
  DLWLogger *v29; // x20
  NSDate *v30; // x21
  id v31; // x22
  id v32; // x23
  double v33; // d0
  OS_dispatch_semaphore *v34; // x19
  __int64 v36; // [xsp+18h] [xbp-48h] BYREF

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
  dispatch_semaphore_wait((dispatch_semaphore_t)v5, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v5);
  if ( !-[DLWScriptItem schedulingEnabled](self, "schedulingEnabled") )
    goto LABEL_4;
  v6 = time(0);
  if ( !self->cron )
  {
    self->cron = ($9C7EE6AF64A5B8557EB201C08673B3E5 *)calloc(1u, 0x1Au);
    v36 = 0;
    v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem pattern](self, "pattern"));
    cron_parse_expr(objc_msgSend(objc_retainAutorelease(v17), "UTF8String"), self->cron, &v36);
    objc_release(v17);
    if ( byte_100804E10 == 1 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem pattern](self, "pattern"));
      -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("script cron expr => [%@]"), v19);
      objc_release(v19);
      objc_release(v18);
    }
    if ( v36 )
    {
      -[DLWScriptItem setError:](self, "setError:", 1);
      if ( byte_100804E10 == 1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("script cron expr parse err => %s"), v36);
        objc_release(v20);
      }
    }
  }
  if ( !-[DLWScriptItem error](self, "error") )
  {
    if ( !v3
      || (v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab")), objc_release(v9), !v9)
      || (-[DLWScriptItem nextActive](self, "nextActive"), v10 <= (double)v6 + 5.0) )
    {
      -[DLWScriptItem setLastActive:](self, "setLastActive:", (double)v6);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
      objc_release(v11);
      if ( v11 )
      {
        -[DLWScriptItem nextActive](self, "nextActive");
        v13 = v12;
        -[DLWScriptItem lastActive](self, "lastActive");
        if ( v13 < v14 )
        {
          cron = self->cron;
          -[DLWScriptItem lastActive](self, "lastActive");
          -[DLWScriptItem setNextActive:](self, "setNextActive:", (double)cron_next(cron, (__int64)v16));
          -[DLWScriptItem evaluateCronScript](self, "evaluateCronScript");
        }
      }
      else
      {
        v21 = self->cron;
        -[DLWScriptItem lastActive](self, "lastActive");
        -[DLWScriptItem setNextActive:](self, "setNextActive:", (double)cron_next(v21, (__int64)v22));
      }
      -[DLWScriptItem nextActive](self, "nextActive");
      v24 = v23;
      -[DLWScriptItem lastActive](self, "lastActive");
      v26 = dispatch_time(0, (__int64)((v24 - v25) * 1000000000.0));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
      objc_release(v27);
      if ( v27 )
      {
        v28 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
        dispatch_source_set_timer((dispatch_source_t)v28, v26, 0xFFFFFFFFFFFFFFFFLL, 0x3E8u);
        objc_release(v28);
      }
      else
      {
        -[DLWScriptItem startCrontabWithTime:](self, "startCrontabWithTime:", v26);
      }
      if ( byte_100804E10 == 1 )
      {
        v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWScriptItem nextActive](self, "nextActive");
        v30 = objc_retainAutoreleasedReturnValue(+[NSDate dateWithTimeIntervalSince1970:](&OBJC_CLASS___NSDate, "dateWithTimeIntervalSince1970:"));
        v31 = objc_retainAutoreleasedReturnValue(-[NSDate commonFormatString](v30, "commonFormatString"));
        v32 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
        -[DLWLogger log:format:](v29, "log:format:", 3, CFSTR("script cron evaluate next => %@ script => %@"), v31, v32);
        objc_release(v32);
        objc_release(v31);
        objc_release(v30);
        objc_release(v29);
      }
    }
    -[DLWScriptItem nextActive](self, "nextActive");
    v8 = v33;
    v34 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
    dispatch_semaphore_signal((dispatch_semaphore_t)v34);
    objc_release(v34);
  }
  else
  {
LABEL_4:
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
    dispatch_semaphore_signal((dispatch_semaphore_t)v7);
    objc_release(v7);
    return 0.0;
  }
  return v8;
}
