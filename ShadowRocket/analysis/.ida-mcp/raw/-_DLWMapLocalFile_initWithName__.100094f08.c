// -[DLWMapLocalFile initWithName:] @ 0x100094f08
DLWMapLocalFile *__cdecl -[DLWMapLocalFile initWithName:](DLWMapLocalFile *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMapLocalFile *v5; // x20
  void *v6; // x0
  __int64 v7; // x1
  NSFileManager *v8; // x21
  NSURL *v9; // x22
  NSURL *v10; // x23
  NSString *v11; // x21
  id v12; // x22
  void *v13; // x23
  NSString *v14; // x22
  objc_super v16; // [xsp+0h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWMapLocalFile;
  v5 = -[DLWMapLocalFile init](&v16, "init");
  if ( v5 )
  {
    v6 = objc_msgSend(v4, "hasPrefix:", CFSTR("MapLocal/"));
    if ( !(_DWORD)v6 )
      goto LABEL_5;
    -[DLWMapLocalFile setIsCloud:](v5, "setIsCloud:", 1);
    v8 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSFileManager URLForUbiquityContainerIdentifier:](v8, "URLForUbiquityContainerIdentifier:", 0));
    objc_release(v8);
    if ( !v9
      || (v10 = objc_retainAutoreleasedReturnValue(-[NSURL URLByAppendingPathComponent:](v9, "URLByAppendingPathComponent:", CFSTR("Documents"))),
          v11 = objc_retainAutoreleasedReturnValue(-[NSURL path](v10, "path")),
          objc_release(v10),
          objc_release(v9),
          !v11) )
    {
LABEL_5:
      v12 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v6, v7));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "URLByAppendingPathComponent:", CFSTR("MapLocal")));
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "path"));
      objc_release(v13);
      objc_release(v12);
    }
    -[DLWMapLocalFile setName:](v5, "setName:", v4);
    v14 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingPathComponent:](v11, "stringByAppendingPathComponent:", v4));
    -[DLWMapLocalFile setPath:](v5, "setPath:", v14);
    objc_release(v14);
    objc_release(v11);
  }
  objc_release(v4);
  return v5;
}
