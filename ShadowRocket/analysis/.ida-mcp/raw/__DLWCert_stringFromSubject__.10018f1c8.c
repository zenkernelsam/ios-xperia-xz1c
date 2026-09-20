// +[DLWCert stringFromSubject:] @ 0x10018f1c8
id __cdecl +[DLWCert stringFromSubject:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x0
  __int64 v5; // x1
  id v6; // x20
  NSString *v7; // x21
  void *v8; // x22
  NSFileManager *v9; // x23
  void *v10; // x24
  unsigned int v11; // w25
  NSString *v12; // x23

  v3 = objc_retain(a3);
  v4 = objc_msgSend(v3, "length");
  if ( (unsigned __int64)v4 > 0xFE )
  {
    v12 = (NSString *)objc_retain(v3);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v4, v5));
    v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Certs/%@.cert"), v3));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "URLByAppendingPathComponent:", v7));
    v9 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "path"));
    v11 = -[NSFileManager fileExistsAtPath:](v9, "fileExistsAtPath:", v10);
    objc_release(v10);
    objc_release(v9);
    if ( v11 )
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithContentsOfURL:encoding:error:](
                &OBJC_CLASS___NSString,
                "stringWithContentsOfURL:encoding:error:",
                v8,
                4,
                0));
    else
      v12 = 0;
    objc_release(v8);
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v12);
}
