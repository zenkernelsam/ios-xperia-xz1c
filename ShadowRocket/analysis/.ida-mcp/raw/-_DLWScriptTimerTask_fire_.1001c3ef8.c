// -[DLWScriptTimerTask fire] @ 0x1001c3ef8
void __cdecl -[DLWScriptTimerTask fire](DLWScriptTimerTask *self, SEL a2)
{
  JSManagedValue *v3; // x20
  JSValue *v4; // x21
  JSManagedValue *v5; // x21
  JSValue *v6; // x22
  NSArray *v7; // x20
  JSManagedValue *v8; // x21
  JSValue *v9; // x22
  JSManagedValue *v10; // x21
  JSValue *v11; // x19
  id v12; // x0
  JSManagedValue *v13; // x21
  JSValue *v14; // x22
  id v15; // x0
  DLWScriptScheduler *v16; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask args](self, "args"));
  v4 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v3, "value"));
  objc_release(v4);
  objc_release(v3);
  if ( !v4
    || (v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask args](self, "args")),
        v6 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v5, "value")),
        v7 = objc_retainAutoreleasedReturnValue(-[JSValue toArray](v6, "toArray")),
        objc_release(v6),
        objc_release(v5),
        !v7) )
  {
    v7 = (NSArray *)objc_retain(__NSArray0__);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask function](self, "function"));
  v9 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v8, "value"));
  objc_release(v9);
  objc_release(v8);
  if ( v9 )
  {
    if ( -[DLWScriptTimerTask repeat](self, "repeat") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask function](self, "function"));
      v11 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v10, "value"));
      v12 = objc_unsafeClaimAutoreleasedReturnValue(-[JSValue callWithArguments:](v11, "callWithArguments:", v7));
      objc_release(v11);
LABEL_11:
      objc_release(v10);
      goto LABEL_12;
    }
    -[DLWScriptTimerTask cancelTimer](self, "cancelTimer");
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask function](self, "function"));
    v14 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v13, "value"));
    v15 = objc_unsafeClaimAutoreleasedReturnValue(-[JSValue callWithArguments:](v14, "callWithArguments:", v7));
    objc_release(v14);
    objc_release(v13);
  }
  else
  {
    -[DLWScriptTimerTask cancelTimer](self, "cancelTimer");
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask scheduler](self, "scheduler"));
  objc_release(v16);
  if ( v16 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask scheduler](self, "scheduler"));
    -[JSManagedValue removeTask:](v10, "removeTask:", self);
    goto LABEL_11;
  }
LABEL_12:
  objc_release(v7);
}
