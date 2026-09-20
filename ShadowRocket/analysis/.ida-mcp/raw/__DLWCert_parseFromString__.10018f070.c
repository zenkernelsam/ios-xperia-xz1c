// +[DLWCert parseFromString:] @ 0x10018f070
id __cdecl +[DLWCert parseFromString:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x1
  id v5; // x20
  DLWCert *v6; // x21
  void *v7; // x22
  NSFileManager *v8; // x23
  void *v9; // x24
  unsigned int v10; // w25
  __CFString *v11; // x23

  v3 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v3, v4));
  if ( (unsigned __int64)objc_msgSend(v3, "length") > 0xFE )
  {
    v6 = -[DLWCert initWithContent:](objc_alloc(&OBJC_CLASS___DLWCert), "initWithContent:", v3);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWCert subject](v6, "subject"));
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Certs/%@.cert"), v3));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "URLByAppendingPathComponent:", v6));
    v8 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "path"));
    v10 = -[NSFileManager fileExistsAtPath:](v8, "fileExistsAtPath:", v9);
    objc_release(v9);
    objc_release(v8);
    if ( v10 )
      v11 = (__CFString *)objc_retain(v3);
    else
      v11 = &stru_100735290;
    objc_release(v7);
  }
  objc_release(v6);
  objc_release(v5);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v11);
}
