// -[DLWScriptMessage startWithScript:queue:done:block:] @ 0x1001ad310
void __cdecl -[DLWScriptMessage startWithScript:queue:done:block:](
        DLWScriptMessage *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x21
  void (__fastcall **v13)(_QWORD); // x22
  void *v14; // x24
  void *v15; // x25
  void *v16; // x24
  DLWScriptEngine *v17; // x24
  OS_dispatch_source *v18; // x24
  dispatch_time_t v19; // x24
  OS_dispatch_source *v20; // x23
  NSObject *v21; // x24
  OS_dispatch_source *v22; // x0
  NSObject *v23; // x24
  dispatch_source_t v24; // x25
  dispatch_time_t v25; // x24
  OS_dispatch_source *v26; // x25
  OS_dispatch_source *v27; // x24
  OS_dispatch_source *v28; // x24
  DLWScriptEngine *v29; // x23
  _QWORD v30[5]; // [xsp+0h] [xbp-C0h] BYREF
  _QWORD block[5]; // [xsp+28h] [xbp-98h] BYREF
  OS_dispatch_source *v32; // [xsp+50h] [xbp-70h]
  id v33; // [xsp+58h] [xbp-68h]
  id v34; // [xsp+60h] [xbp-60h]
  id v35; // [xsp+68h] [xbp-58h]

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = (void (__fastcall **)(_QWORD))objc_retain(a6);
  if ( !+[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    v21 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001AD6FC;
    block[3] = &unk_10071D7C8;
    block[4] = self;
    v32 = (OS_dispatch_source *)objc_retain(v10);
    v33 = objc_retain(v11);
    v34 = objc_retain(v12);
    v35 = objc_retain(v13);
    dispatch_async(v21, block);
    objc_release(v21);
    objc_release(v35);
    objc_release(v34);
    objc_release(v33);
    v22 = v32;
LABEL_10:
    objc_release(v22);
    goto LABEL_11;
  }
  if ( !-[DLWScriptMessage invalidated](self, "invalidated") )
  {
    -[DLWScriptMessage setFinished:](self, "setFinished:", 0);
    -[DLWScriptMessage setQueue:](self, "setQueue:", v11);
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "scriptPath"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "lastPathComponent"));
    -[DLWScriptMessage setScriptPath:](self, "setScriptPath:", v15);
    objc_release(v15);
    objc_release(v14);
    v16 = objc_msgSend(v12, "copy");
    -[DLWScriptMessage setDone:](self, "setDone:", v16);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(
            +[DLWScriptEngine scriptEngineWithScript:message:](
              &OBJC_CLASS___DLWScriptEngine,
              "scriptEngineWithScript:message:",
              v10,
              self));
    -[DLWScriptMessage setEngine:](self, "setEngine:", v17);
    objc_release(v17);
    -[DLWScriptMessage setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage timer](self, "timer"));
    objc_release(v18);
    if ( v18 )
    {
      v19 = dispatch_time(0, 1000000000LL * (_QWORD)objc_msgSend(v10, "timeout"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage timer](self, "timer"));
      dispatch_source_set_timer((dispatch_source_t)v20, v19, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
LABEL_9:
      v22 = v20;
      goto LABEL_10;
    }
    v23 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    v24 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v23);
    -[DLWScriptMessage setTimer:](self, "setTimer:", v24);
    objc_release(v24);
    objc_release(v23);
    v25 = dispatch_time(0, 1000000000LL * (_QWORD)objc_msgSend(v10, "timeout"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage timer](self, "timer"));
    dispatch_source_set_timer((dispatch_source_t)v26, v25, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
    objc_release(v26);
    v27 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage timer](self, "timer"));
    v30[0] = _NSConcreteStackBlock;
    v30[1] = 3254779904LL;
    v30[2] = sub_1001AD788;
    v30[3] = &unk_100718448;
    v30[4] = self;
    dispatch_source_set_event_handler((dispatch_source_t)v27, v30);
    objc_release(v27);
    v28 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage timer](self, "timer"));
    dispatch_resume((dispatch_object_t)v28);
    objc_release(v28);
    v29 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
    LODWORD(v28) = -[DLWScriptEngine isWebView](v29, "isWebView");
    objc_release(v29);
    if ( !(_DWORD)v28 )
    {
      v20 = (OS_dispatch_source *)objc_retainAutoreleasedReturnValue(
                                    +[DLWScriptMessageManager sharedManager](
                                      &OBJC_CLASS___DLWScriptMessageManager,
                                      "sharedManager"));
      -[OS_dispatch_source dispatchAsyncWithBlock:](v20, "dispatchAsyncWithBlock:", v13);
      goto LABEL_9;
    }
    v13[2](v13);
  }
LABEL_11:
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}
