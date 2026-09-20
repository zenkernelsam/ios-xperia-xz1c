// -[DLWScriptFile initWithName:content:] @ 0x1000225a4
DLWScriptFile *__cdecl -[DLWScriptFile initWithName:content:](DLWScriptFile *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWScriptFile *v8; // x21
  void *v9; // x22
  void *v10; // x0
  __int64 v11; // x1
  NSFileManager *v12; // x22
  NSURL *v13; // x23
  NSURL *v14; // x24
  NSString *v15; // x22
  id v16; // x23
  void *v17; // x24
  NSString *v18; // x23
  NSString *v19; // x23
  objc_super v21; // [xsp+0h] [xbp-40h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v21.receiver = self;
  v21.super_class = (Class)&OBJC_CLASS___DLWScriptFile;
  v8 = -[DLWScriptFile init](&v21, "init");
  if ( v8 )
  {
    if ( ((unsigned int)objc_msgSend(v6, "hasSuffix:", CFSTR(".js")) & 1) == 0 )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "stringByAppendingString:", CFSTR(".js")));
      objc_release(v6);
      v6 = v9;
    }
    v10 = objc_msgSend(v6, "hasPrefix:", CFSTR("Script/"));
    if ( !(_DWORD)v10 )
      goto LABEL_7;
    -[DLWScriptFile setIsCloud:](v8, "setIsCloud:", 1);
    v12 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v13 = objc_retainAutoreleasedReturnValue(-[NSFileManager URLForUbiquityContainerIdentifier:](v12, "URLForUbiquityContainerIdentifier:", 0));
    objc_release(v12);
    if ( !v13
      || (v14 = objc_retainAutoreleasedReturnValue(-[NSURL URLByAppendingPathComponent:](v13, "URLByAppendingPathComponent:", CFSTR("Documents"))),
          v15 = objc_retainAutoreleasedReturnValue(-[NSURL path](v14, "path")),
          objc_release(v14),
          objc_release(v13),
          !v15) )
    {
LABEL_7:
      v16 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v10, v11));
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "URLByAppendingPathComponent:", CFSTR("Script")));
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "path"));
      objc_release(v17);
      objc_release(v16);
    }
    -[DLWScriptFile setName:](v8, "setName:", v6);
    v18 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingPathComponent:](v15, "stringByAppendingPathComponent:", v6));
    -[DLWScriptFile setPath:](v8, "setPath:", v18);
    objc_release(v18);
    -[DLWScriptFile setSize:](v8, "setSize:", objc_msgSend(v7, "length"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptFile path](v8, "path"));
    objc_msgSend(v7, "writeToFile:atomically:encoding:error:", v19, 0, 4, 0);
    objc_release(v19);
    objc_release(v15);
  }
  objc_release(v7);
  objc_release(v6);
  return v8;
}
