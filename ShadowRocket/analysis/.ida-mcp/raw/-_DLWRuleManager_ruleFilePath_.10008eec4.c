// -[DLWRuleManager ruleFilePath] @ 0x10008eec4
id __cdecl -[DLWRuleManager ruleFilePath](DLWRuleManager *self, SEL a2)
{
  id v3; // x19
  void *v4; // x21
  NSString *v5; // x23
  NSString *v6; // x22
  NSString *v7; // x20
  NSFileManager *v8; // x21
  void *v9; // x22
  NSString *v10; // x21
  NSFileManager *v11; // x20
  NSBundle *v12; // x22
  NSBundle *v13; // x20
  id v14; // x21

  v3 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](self, "fileName"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@.rule"), v5));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingPathComponent:", v6));
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  v8 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  LOBYTE(v6) = -[NSFileManager fileExistsAtPath:](v8, "fileExistsAtPath:", v7);
  objc_release(v8);
  if ( ((unsigned __int8)v6 & 1) == 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "stringByAppendingPathComponent:", CFSTR("default.db.rule")));
    objc_release(v7);
    objc_release(v9);
    v11 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    LOBYTE(v9) = -[NSFileManager fileExistsAtPath:](v11, "fileExistsAtPath:", v10);
    objc_release(v11);
    if ( ((unsigned __int8)v9 & 1) != 0 )
    {
      v7 = v10;
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v7 = objc_retainAutoreleasedReturnValue(-[NSBundle pathForResource:ofType:](v12, "pathForResource:ofType:", CFSTR("default"), CFSTR("rule")));
      objc_release(v10);
      objc_release(v12);
      if ( !v7 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
        v14 = objc_retainAutoreleasedReturnValue(-[NSBundle packetTunnelPath](v13, "packetTunnelPath"));
        objc_release(v13);
        v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "stringByAppendingPathComponent:", CFSTR("default.rule")));
        objc_release(v14);
      }
    }
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
