// -[DLWIdentityFile initWithFileName:] @ 0x100190914
DLWIdentityFile *__cdecl -[DLWIdentityFile initWithFileName:](DLWIdentityFile *self, SEL a2, id a3)
{
  id v4; // x19
  DLWIdentityFile *v5; // x0
  DLWIdentityFile *v6; // x20
  id v7; // x21
  void *v8; // x22
  void *v9; // x23
  void *v10; // x22
  void *v11; // x23
  objc_super v13; // [xsp+0h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWIdentityFile;
  v5 = -[DLWIdentityFile init](&v13, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWCert setName:](v5, "setName:", v4);
    -[DLWCert setSubject:](v6, "setSubject:", v4);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile items](v6, "items"));
    if ( objc_msgSend(v7, "count") == (void *)2 )
    {
      -[DLWIdentityFile setIsAvailable:](v6, "setIsAvailable:", 1);
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "firstObject"));
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "dataUsingEncoding:", 4));
      -[DLWIdentityFile setPassword:](v6, "setPassword:", v9);
      objc_release(v9);
      objc_release(v8);
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "lastObject"));
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "dataUsingEncoding:", 4));
      -[DLWIdentityFile setData:](v6, "setData:", v11);
      objc_release(v11);
      objc_release(v10);
    }
    objc_release(v7);
  }
  objc_release(v4);
  return v6;
}
