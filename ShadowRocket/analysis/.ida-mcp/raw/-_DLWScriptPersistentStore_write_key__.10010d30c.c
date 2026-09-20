// -[DLWScriptPersistentStore write:key:] @ 0x10010d30c
bool __cdecl -[DLWScriptPersistentStore write:key:](DLWScriptPersistentStore *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x22
  __int64 v8; // x0
  NSString *v9; // x21
  __int64 v10; // x0
  __int64 v11; // x0
  NSUserDefaults *v12; // x22
  bool v13; // w20
  NSObject *v14; // x22
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v7, v8) & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("js.%@"), v7));
    objc_release(v7);
    v10 = objc_opt_class(&OBJC_CLASS___NSNull);
    if ( (objc_opt_isKindOfClass(v6, v10) & 1) != 0 || !v6 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](self, "userDefaults"));
      -[NSUserDefaults removeObjectForKey:](v12, "removeObjectForKey:", v9);
    }
    else
    {
      v11 = objc_opt_class(&OBJC_CLASS___NSString);
      if ( (objc_opt_isKindOfClass(v6, v11) & 1) == 0 )
      {
        v13 = 0;
        goto LABEL_9;
      }
      v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](self, "userDefaults"));
      -[NSUserDefaults setObject:forKey:](v12, "setObject:forKey:", v6, v9);
    }
    objc_release(v12);
    v14 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10010D4A4;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async(v14, block);
    objc_release(v14);
    v13 = 1;
  }
  else
  {
    v13 = 0;
    v9 = (NSString *)v7;
  }
LABEL_9:
  objc_release(v9);
  objc_release(v6);
  return v13;
}
