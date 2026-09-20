// -[DLWConfigReader initWithPath:] @ 0x100105d3c
DLWConfigReader *__cdecl -[DLWConfigReader initWithPath:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x19
  DLWConfigReader *v5; // x0
  DLWConfigReader *v6; // x20
  FMDatabase *v7; // x21
  __int64 v8; // x1
  void *v9; // x21
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWConfigReader;
  v5 = -[DLWConfigReader init](&v11, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWConfigReader setPath:](v5, "setPath:", v4);
    v7 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v4));
    -[DLWConfigReader setDb:](v6, "setDb:", v7);
    objc_release(v7);
    v9 = (void *)objc_opt_new(&OBJC_CLASS___NSLock, v8);
    -[DLWConfigReader setLock:](v6, "setLock:", v9);
    objc_release(v9);
  }
  objc_release(v4);
  return v6;
}
