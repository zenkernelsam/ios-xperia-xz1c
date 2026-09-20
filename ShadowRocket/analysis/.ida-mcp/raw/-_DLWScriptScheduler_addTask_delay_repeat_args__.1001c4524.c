// -[DLWScriptScheduler addTask:delay:repeat:args:] @ 0x1001c4524
// local variable allocation has failed, the output may be wrong!
unsigned __int64 __cdecl -[DLWScriptScheduler addTask:delay:repeat:args:](
        DLWScriptScheduler *self,
        SEL a2,
        id a3,
        int a4,
        bool a5,
        id a6)
{
  _BOOL8 v6; // x20
  id v10; // x24
  id v11; // x25
  DLWScriptTimerTask *v12; // x19
  JSManagedValue *v13; // x23
  JSManagedValue *v14; // x23
  unsigned __int64 v15; // x23
  NSMutableDictionary *v16; // x22
  NSNumber *v17; // x23
  int64_t v18; // x21
  dispatch_time_t v19; // x22
  uint64_t v20; // x20
  NSObject *v21; // x21
  dispatch_source_t v22; // x23
  NSObject *v23; // x21
  NSObject *v24; // x20
  id *v25; // x22
  DLWScriptTimerTask *v26; // x21
  NSObject *v27; // x20
  DLWScriptTimerTask *v28; // x0
  unsigned __int64 v29; // x20
  _QWORD v31[4]; // [xsp+0h] [xbp-90h] BYREF
  DLWScriptTimerTask *v32; // [xsp+20h] [xbp-70h] BYREF
  _QWORD handler[4]; // [xsp+28h] [xbp-68h] BYREF
  DLWScriptTimerTask *v34; // [xsp+48h] [xbp-48h] BYREF

  v6 = a5;
  v10 = objc_retain(a6);
  v11 = objc_retain(a3);
  v12 = -[DLWScriptTimerTask initWithScheduler:](
          objc_alloc(&OBJC_CLASS___DLWScriptTimerTask),
          "initWithScheduler:",
          self);
  v13 = objc_retainAutoreleasedReturnValue(
          +[JSManagedValue managedValueWithValue:andOwner:](
            &OBJC_CLASS___JSManagedValue,
            "managedValueWithValue:andOwner:",
            v11,
            self));
  objc_release(v11);
  -[DLWScriptTimerTask setFunction:](v12, "setFunction:", v13);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(
          +[JSManagedValue managedValueWithValue:andOwner:](
            &OBJC_CLASS___JSManagedValue,
            "managedValueWithValue:andOwner:",
            v10,
            self));
  objc_release(v10);
  -[DLWScriptTimerTask setArgs:](v12, "setArgs:", v14);
  objc_release(v14);
  -[DLWScriptTimerTask setRepeat:](v12, "setRepeat:", v6);
  v15 = -[DLWScriptScheduler timerId](self, "timerId");
  -[DLWScriptScheduler setTimerId:](self, "setTimerId:", v15 + 1);
  -[DLWScriptTimerTask setTimerId:](v12, "setTimerId:", v15 + 1);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks"));
  v17 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithUnsignedLongLong:](
            &OBJC_CLASS___NSNumber,
            "numberWithUnsignedLongLong:",
            -[DLWScriptTimerTask timerId](v12, "timerId")));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v16, "setObject:forKeyedSubscript:", v12, v17);
  objc_release(v17);
  objc_release(v16);
  if ( a4 < 1 )
  {
    v27 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    v31[0] = _NSConcreteStackBlock;
    v31[1] = 3254779904LL;
    v31[2] = sub_1001C4894;
    v31[3] = &unk_100718448;
    v25 = (id *)&v32;
    v32 = v12;
    v28 = objc_retain(v12);
    dispatch_async(v27, v31);
  }
  else
  {
    v18 = 1000000LL * (unsigned int)a4;
    v19 = dispatch_time(0, v18);
    if ( v6 )
      v20 = v18;
    else
      v20 = -1;
    v21 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    v22 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v21);
    -[DLWScriptTimerTask setTimer:](v12, "setTimer:", v22);
    objc_release(v22);
    objc_release(v21);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask timer](v12, "timer"));
    dispatch_source_set_timer(v23, v19, v20, 0x989680u);
    objc_release(v23);
    v24 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask timer](v12, "timer"));
    handler[0] = _NSConcreteStackBlock;
    handler[1] = 3254779904LL;
    handler[2] = sub_1001C4860;
    handler[3] = &unk_100718448;
    v25 = (id *)&v34;
    v34 = v12;
    v26 = objc_retain(v12);
    dispatch_source_set_event_handler(v24, handler);
    objc_release(v24);
    v27 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask timer](v26, "timer"));
    dispatch_resume(v27);
  }
  objc_release(v27);
  objc_release(*v25);
  v29 = -[DLWScriptTimerTask timerId](v12, "timerId");
  objc_release(v12);
  return v29;
}
