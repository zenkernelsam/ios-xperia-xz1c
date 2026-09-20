// -[DLWScriptItem startUpdateWithDelay:] @ 0x100007ee0
void __cdecl -[DLWScriptItem startUpdateWithDelay:](DLWScriptItem *self, SEL a2, double a3)
{
  OS_dispatch_semaphore *v5; // x20
  OS_dispatch_source *v6; // x20
  DLWLogger *v7; // x20
  id v8; // x21
  uint64_t v9; // x20
  dispatch_time_t v10; // x21
  NSObject *v11; // x22
  dispatch_source_t v12; // x23
  OS_dispatch_source *v13; // x22
  OS_dispatch_source *v14; // x20
  OS_dispatch_source *v15; // x20
  OS_dispatch_semaphore *v16; // x19
  OS_dispatch_semaphore *v17; // x19
  _QWORD handler[4]; // [xsp+10h] [xbp-70h] BYREF
  id v19; // [xsp+30h] [xbp-50h] BYREF
  id location; // [xsp+38h] [xbp-48h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
  dispatch_semaphore_wait((dispatch_semaphore_t)v5, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v5);
  if ( -[DLWScriptItem schedulingEnabled](self, "schedulingEnabled") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem updater](self, "updater"));
    objc_release(v6);
    if ( !v6 )
    {
      if ( byte_100804E10 == 1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
        -[DLWLogger log:format:](
          v7,
          "log:format:",
          3,
          CFSTR("script try to fetch remote script %@ in %f seconds"),
          v8,
          *(_QWORD *)&a3);
        objc_release(v8);
        objc_release(v7);
      }
      v9 = 1000000000 * -[DLWScriptItem scriptUpdateInterval](self, "scriptUpdateInterval");
      v10 = dispatch_time(0, (__int64)a3);
      v11 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
      v12 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v11);
      -[DLWScriptItem setUpdater:](self, "setUpdater:", v12);
      objc_release(v12);
      objc_release(v11);
      v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem updater](self, "updater"));
      dispatch_source_set_timer((dispatch_source_t)v13, v10, v9, 0x2540BE400uLL);
      objc_release(v13);
      objc_initWeak(&location, self);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem updater](self, "updater"));
      handler[0] = _NSConcreteStackBlock;
      handler[1] = 3254779904LL;
      handler[2] = sub_100008198;
      handler[3] = &unk_100718478;
      objc_copyWeak(&v19, &location);
      dispatch_source_set_event_handler((dispatch_source_t)v14, handler);
      objc_release(v14);
      v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem updater](self, "updater"));
      dispatch_resume((dispatch_object_t)v15);
      objc_release(v15);
      objc_destroyWeak(&v19);
      objc_destroyWeak(&location);
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
    dispatch_semaphore_signal((dispatch_semaphore_t)v16);
    objc_release(v16);
  }
  else
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
    dispatch_semaphore_signal((dispatch_semaphore_t)v17);
    objc_release(v17);
  }
}
