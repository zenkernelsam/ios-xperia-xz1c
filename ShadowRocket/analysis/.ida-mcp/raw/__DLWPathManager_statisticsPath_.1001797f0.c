// +[DLWPathManager statisticsPath] @ 0x1001797f0
id __cdecl +[DLWPathManager statisticsPath](id a1, SEL a2)
{
  id v2; // x19
  void *v3; // x21
  void *v4; // x20
  NSFileManager *v5; // x21
  unsigned int v6; // w22
  NSFileManager *v7; // x21
  void *v8; // x21
  void *v9; // x22

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100161974(a1, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "path"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByAppendingPathComponent:", CFSTR("statistics.sqlite")));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v6 = -[NSFileManager fileExistsAtPath:](v5, "fileExistsAtPath:", v4);
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    -[NSFileManager removeItemAtPath:error:](v7, "removeItemAtPath:error:", v4, 0);
    objc_release(v7);
  }
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "path"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "stringByAppendingPathComponent:", CFSTR("statistics2.sqlite")));
  objc_release(v8);
  objc_release(v4);
  objc_release(v2);
  return objc_autoreleaseReturnValue(v9);
}
