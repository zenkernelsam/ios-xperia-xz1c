// -[DLWServerManager saveIfNeeded] @ 0x100074748
void __cdecl -[DLWServerManager saveIfNeeded](DLWServerManager *self, SEL a2)
{
  id v3; // x19
  id v4; // x22
  void *v5; // x21
  void *v6; // x22
  unsigned __int8 v7; // w23
  id v8; // x22
  void *v9; // x23
  _BOOL8 v10; // x0
  __int64 v11; // x1
  id v12; // x22
  void *v13; // x24
  void *v14; // x23
  NSFileManager *v15; // x24
  unsigned __int8 v16; // w25

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager current](self, "current"));
  v4 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "proxyServerName"));
  objc_release(v4);
  if ( !objc_msgSend(v5, "length")
    || (v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "localizedDescription")),
        v7 = (unsigned __int8)objc_msgSend(v5, "isEqualToString:", v6),
        objc_release(v6),
        (v7 & 1) == 0) )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "localizedDescription"));
    objc_msgSend(v8, "setProxyServerName:", v9);
    objc_release(v9);
    objc_release(v8);
  }
  v10 = -[DLWServerManager widgetServersChanged](self, "widgetServersChanged");
  if ( v10 )
  {
    -[DLWServerManager saveWidgetServers](self, "saveWidgetServers");
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v10, v11));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "path"));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "stringByAppendingPathComponent:", CFSTR("DLWWidgetManager")));
    objc_release(v13);
    v15 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v16 = -[NSFileManager fileExistsAtPath:](v15, "fileExistsAtPath:", v14);
    objc_release(v15);
    if ( (v16 & 1) == 0 )
      -[DLWServerManager saveWidgetServers](self, "saveWidgetServers");
    objc_release(v14);
    objc_release(v12);
  }
  objc_release(v5);
  objc_release(v3);
}
