// -[DLWCert initWithContent:] @ 0x10018ee18
DLWCert *__cdecl -[DLWCert initWithContent:](DLWCert *self, SEL a2, id a3)
{
  id v4; // x19
  DLWCert *v5; // x0
  DLWCert *v6; // x20
  id v7; // x21
  NSString *v8; // x22
  __int64 v9; // x0
  __int64 v10; // x1
  id v11; // x22
  NSString *v12; // x24
  NSString *v13; // x23
  void *v14; // x24
  objc_super v16; // [xsp+10h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWCert;
  v5 = -[DLWCert init](&v16, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWCert setSubject:](v5, "setSubject:", &stru_100735290);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWCert parseCertsWithString:](v6, "parseCertsWithString:", v4));
    if ( objc_msgSend(v7, "count") )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWCert subject](v6, "subject"));
      -[DLWCert setName:](v6, "setName:", v8);
      objc_release(v8);
      v11 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v9, v10));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWCert subject](v6, "subject"));
      v13 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Certs/%@.cert"), v12));
      objc_release(v12);
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "URLByAppendingPathComponent:", v13));
      objc_msgSend(v4, "writeToURL:atomically:encoding:error:", v14, 1, 4, 0);
      objc_release(v14);
      objc_release(v13);
      objc_release(v11);
    }
    objc_release(v7);
  }
  objc_release(v4);
  return v6;
}
