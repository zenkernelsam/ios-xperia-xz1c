// -[DLWServerNotify init] @ 0x1000ffe50
DLWServerNotify *__cdecl -[DLWServerNotify init](DLWServerNotify *self, SEL a2)
{
  DLWServerNotify *v2; // x0
  __int64 v3; // x1
  DLWServerNotify *v4; // x19
  id v5; // x20
  void *v6; // x21
  NSFileManager *v7; // x21
  NSURL *v8; // x22
  NSString *v9; // x23
  unsigned __int8 v10; // w24
  NSURL *v11; // x21
  objc_super v13; // [xsp+0h] [xbp-40h] BYREF

  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWServerNotify;
  v2 = -[DLWServerNotify init](&v13, "init");
  v4 = v2;
  if ( v2 )
  {
    v5 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v2, v3));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "URLByAppendingPathComponent:", CFSTR("DLWServerNotify.nosync")));
    -[DLWServerNotify setFileURL:](v4, "setFileURL:", v6);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileURL](v4, "fileURL"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSURL path](v8, "path"));
    v10 = -[NSFileManager fileExistsAtPath:](v7, "fileExistsAtPath:", v9);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
    if ( (v10 & 1) == 0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileURL](v4, "fileURL"));
      objc_msgSend(&stru_100735290, "writeToURL:atomically:encoding:error:", v11, 1, 4, 0);
      objc_release(v11);
    }
    -[DLWServerNotify setFileDescriptor:](v4, "setFileDescriptor:", 0);
    objc_release(v5);
  }
  return v4;
}
