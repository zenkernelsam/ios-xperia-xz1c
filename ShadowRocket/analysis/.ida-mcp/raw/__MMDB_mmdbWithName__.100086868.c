// +[MMDB mmdbWithName:] @ 0x100086868
MMDB *__cdecl +[MMDB mmdbWithName:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x1
  void *v5; // x20
  __int64 v6; // x1
  id v7; // x21
  void *v8; // x23
  NSString *v9; // x22
  NSFileManager *v10; // x23
  unsigned int v11; // w24
  DLWLogger *v12; // x23
  void *v13; // x23
  NSBundle *v14; // x24
  NSString *v15; // x25
  NSBundle *v16; // x22
  id v17; // x24
  DLWLogger *v18; // x24

  v3 = objc_retain(a3);
  v5 = (void *)objc_opt_new(&OBJC_CLASS___MMDB, v4);
  v7 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v5, v6));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "path"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "stringByAppendingPathComponent:", v3));
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v11 = -[NSFileManager fileExistsAtPath:](v10, "fileExistsAtPath:", v9);
  objc_release(v10);
  if ( v11 )
  {
    objc_msgSend(v5, "loadAtPath:", v9);
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v12,
        "log:format:",
        3,
        CFSTR("rule manager mmdb custom geoip lite2 database %@ => %d"),
        v3,
        objc_msgSend(v5, "success"));
      objc_release(v12);
    }
  }
  if ( ((unsigned int)objc_msgSend(v5, "success") & 1) == 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByDeletingPathExtension"));
    v14 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
    v15 = objc_retainAutoreleasedReturnValue(-[NSBundle pathForResource:ofType:](v14, "pathForResource:ofType:", v13, CFSTR("mmdb")));
    objc_release(v9);
    objc_release(v14);
    v9 = v15;
    if ( !v15 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v17 = objc_retainAutoreleasedReturnValue(-[NSBundle packetTunnelPath](v16, "packetTunnelPath"));
      objc_release(v16);
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "stringByAppendingPathComponent:", v3));
      objc_release(v17);
    }
    objc_msgSend(v5, "loadAtPath:", v9);
    if ( byte_100804E10 == 1 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v18,
        "log:format:",
        3,
        CFSTR("rule manager mmdb system geoip lite2 database %@ => %d"),
        v3,
        objc_msgSend(v5, "success"));
      objc_release(v18);
    }
    objc_release(v13);
  }
  objc_release(v9);
  objc_release(v7);
  objc_release(v3);
  return (MMDB *)objc_autoreleaseReturnValue(v5);
}
