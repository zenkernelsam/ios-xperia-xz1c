// -[DLWIdentityFile initWithName:identity:password:] @ 0x100190a58
DLWIdentityFile *__cdecl -[DLWIdentityFile initWithName:identity:password:](
        DLWIdentityFile *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  __CFString *v10; // x21
  DLWIdentityFile *v11; // x0
  DLWIdentityFile *v12; // x22
  const __CFString *v13; // x25
  void *v14; // x24
  NSString *v15; // x23
  id v16; // x24
  objc_super v18; // [xsp+10h] [xbp-50h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = (__CFString *)objc_retain(a5);
  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWIdentityFile;
  v11 = -[DLWIdentityFile init](&v18, "init");
  v12 = v11;
  if ( v11 )
  {
    -[DLWIdentityFile setIsAvailable:](
      v11,
      "setIsAvailable:",
      -[DLWIdentityFile parseIdentity:password:](v11, "parseIdentity:password:", v9, v10));
    if ( -[DLWIdentityFile isAvailable](v12, "isAvailable") )
    {
      -[DLWCert setName:](v12, "setName:", v8);
      -[DLWCert setSubject:](v12, "setSubject:", v8);
      if ( v10 )
        v13 = v10;
      else
        v13 = &stru_100735290;
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "base64String"));
      v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v13, v14));
      objc_release(v14);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile file](v12, "file"));
      -[NSString writeToFile:atomically:encoding:error:](v15, "writeToFile:atomically:encoding:error:", v16, 1, 4, 0);
      objc_release(v16);
      objc_release(v15);
    }
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
