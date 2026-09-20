// -[DLWScriptItem startCrontabWithTime:] @ 0x100007794
void __cdecl -[DLWScriptItem startCrontabWithTime:](DLWScriptItem *self, SEL a2, unsigned __int64 a3)
{
  NSObject *v5; // x21
  dispatch_source_t v6; // x22
  OS_dispatch_source *v7; // x21
  OS_dispatch_source *v8; // x20
  OS_dispatch_source *v9; // x20
  OS_dispatch_source *v10; // x19
  _QWORD v11[4]; // [xsp+8h] [xbp-98h] BYREF
  id v12; // [xsp+28h] [xbp-78h] BYREF
  _QWORD handler[4]; // [xsp+30h] [xbp-70h] BYREF
  id v14; // [xsp+50h] [xbp-50h] BYREF
  id location; // [xsp+58h] [xbp-48h] BYREF

  v5 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
  v6 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v5);
  -[DLWScriptItem setCrontab:](self, "setCrontab:", v6);
  objc_release(v6);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
  dispatch_source_set_timer((dispatch_source_t)v7, a3, 0xFFFFFFFFFFFFFFFFLL, 0x3E8u);
  objc_release(v7);
  objc_initWeak(&location, self);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_100007978;
  handler[3] = &unk_100718478;
  objc_copyWeak(&v14, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v8, handler);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_1000079F4;
  v11[3] = &unk_100718478;
  objc_copyWeak(&v12, &location);
  dispatch_source_set_cancel_handler((dispatch_source_t)v9, v11);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
  dispatch_resume((dispatch_object_t)v10);
  objc_release(v10);
  objc_destroyWeak(&v12);
  objc_destroyWeak(&v14);
  objc_destroyWeak(&location);
}
