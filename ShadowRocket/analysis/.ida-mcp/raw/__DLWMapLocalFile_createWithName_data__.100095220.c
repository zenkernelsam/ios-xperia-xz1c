// +[DLWMapLocalFile createWithName:data:] @ 0x100095220
void __cdecl +[DLWMapLocalFile createWithName:data:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x21
  __int64 v7; // x1
  id v8; // x20
  void *v9; // x23
  void *v10; // x22
  NSFileManager *v11; // x23
  unsigned __int8 v12; // w24
  NSFileManager *v13; // x23
  void *v14; // x23
  __int64 v15; // [xsp+8h] [xbp-48h] BYREF

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v6, v7));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "URLByAppendingPathComponent:", CFSTR("MapLocal")));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "path"));
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v12 = -[NSFileManager fileExistsAtPath:](v11, "fileExistsAtPath:", v10);
  objc_release(v11);
  if ( (v12 & 1) == 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v15 = 0;
    -[NSFileManager createDirectoryAtPath:withIntermediateDirectories:attributes:error:](
      v13,
      "createDirectoryAtPath:withIntermediateDirectories:attributes:error:",
      v10,
      1,
      0,
      &v15);
    objc_release(v13);
  }
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "stringByAppendingPathComponent:", v5));
  objc_release(v10);
  objc_msgSend(v6, "writeToFile:atomically:", v14, 1);
  objc_release(v6);
  objc_release(v14);
  objc_release(v8);
  objc_release(v5);
}
