// -[DLWConfigReader initWithName:] @ 0x100105e04
DLWConfigReader *__cdecl -[DLWConfigReader initWithName:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x19
  DLWConfigReader *v5; // x20
  id v6; // x21
  void *v7; // x22
  NSString *v8; // x22
  FMDatabase *v9; // x21
  __int64 v10; // x1
  void *v11; // x21
  objc_super v13; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWConfigReader;
  v5 = -[DLWConfigReader init](&v13, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWPathManager databaseDirectory](&OBJC_CLASS___DLWPathManager, "databaseDirectory"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "stringByAppendingPathComponent:", v4));
    -[DLWConfigReader setPath:](v5, "setPath:", v7);
    objc_release(v7);
    objc_release(v6);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader path](v5, "path"));
    v9 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v8));
    -[DLWConfigReader setDb:](v5, "setDb:", v9);
    objc_release(v9);
    objc_release(v8);
    v11 = (void *)objc_opt_new(&OBJC_CLASS___NSLock, v10);
    -[DLWConfigReader setLock:](v5, "setLock:", v11);
    objc_release(v11);
  }
  objc_release(v4);
  return v5;
}
