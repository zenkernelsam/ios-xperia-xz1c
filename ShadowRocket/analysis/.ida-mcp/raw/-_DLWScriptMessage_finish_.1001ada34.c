// -[DLWScriptMessage finish] @ 0x1001ada34
void __cdecl -[DLWScriptMessage finish](DLWScriptMessage *self, SEL a2)
{
  OS_dispatch_queue *v3; // x0
  OS_dispatch_queue *v4; // x21
  OS_dispatch_queue *v5; // x0
  NSObject *v6; // x20
  id v7; // x0
  NSObject *v8; // x20
  _QWORD v9[6]; // [xsp+8h] [xbp-A8h] BYREF
  __int64 v10; // [xsp+38h] [xbp-78h] BYREF
  __int64 *v11; // [xsp+40h] [xbp-70h]
  __int64 v12; // [xsp+48h] [xbp-68h]
  __int64 (__fastcall *v13)(); // [xsp+50h] [xbp-60h]
  __int64 (__fastcall *v14)(); // [xsp+58h] [xbp-58h]
  id v15; // [xsp+60h] [xbp-50h]
  _QWORD block[5]; // [xsp+68h] [xbp-48h] BYREF

  if ( +[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    if ( -[DLWScriptMessage finished](self, "finished") )
      return;
    -[DLWScriptMessage setFinished:](self, "setFinished:", 1);
    -[DLWScriptMessage stopTimer](self, "stopTimer");
    v10 = 0;
    v11 = &v10;
    v12 = 0x3032000000LL;
    v13 = sub_1001ADC2C;
    v14 = sub_1001ADC54;
    v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage done](self, "done"));
    -[DLWScriptMessage setDone:](self, "setDone:", 0);
    if ( v11[5] )
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage queue](self, "queue"));
      v4 = v3;
      if ( v3 )
        v5 = objc_retain(v3);
      else
        v5 = (OS_dispatch_queue *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
      v8 = (NSObject *)v5;
      objc_release(v4);
      v9[0] = _NSConcreteStackBlock;
      v9[1] = 3254779904LL;
      v9[2] = sub_1001ADC5C;
      v9[3] = &unk_100718970;
      v9[4] = self;
      v9[5] = &v10;
      dispatch_async(v8, v9);
      objc_release(v8);
    }
    else
    {
      -[DLWScriptMessage invalidate](self, "invalidate");
    }
    _Block_object_dispose(&v10, 8);
    v7 = v15;
  }
  else
  {
    v6 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001ADBFC;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async(v6, block);
    v7 = v6;
  }
  objc_release(v7);
}
