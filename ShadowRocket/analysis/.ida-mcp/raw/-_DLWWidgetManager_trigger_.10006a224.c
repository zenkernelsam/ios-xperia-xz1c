// -[DLWWidgetManager trigger] @ 0x10006a224
void __cdecl -[DLWWidgetManager trigger](DLWWidgetManager *self, SEL a2)
{
  id v3; // x20
  id v4; // x0
  void *v5; // x8
  __int64 v6; // x0
  __int64 v7; // x1
  id v8; // x20
  void *v9; // x22
  void *v10; // x21
  NSFileManager *v11; // x22
  unsigned int v12; // w23
  id v13; // x22

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "proxyServerId"));
  v5 = (void *)qword_100801478;
  qword_100801478 = (__int64)v4;
  objc_release(v5);
  objc_release(v3);
  v8 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v6, v7));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "path"));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "stringByAppendingPathComponent:", CFSTR("DLWWidgetManager")));
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v12 = -[NSFileManager fileExistsAtPath:](v11, "fileExistsAtPath:", v10);
  objc_release(v11);
  if ( v12 )
  {
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:objectClass:](
              &OBJC_CLASS___NSKeyedUnarchiver,
              "safe_unarchiveObjectWithFile:objectClass:",
              v10,
              objc_opt_class(&OBJC_CLASS___DLWServer)));
    -[DLWWidgetManager setServers:](self, "setServers:", v13);
    objc_release(v13);
  }
  else
  {
    -[DLWWidgetManager setServers:](self, "setServers:", __NSArray0__);
  }
  objc_release(v10);
  objc_release(v8);
}
