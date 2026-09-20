// -[DLWCert remove] @ 0x10018fbec
void __cdecl -[DLWCert remove](DLWCert *self, SEL a2)
{
  id v3; // x19
  NSString *v4; // x22
  NSString *v5; // x20
  void *v6; // x21
  NSFileManager *v7; // x22
  void *v8; // x23
  unsigned int v9; // w24
  NSFileManager *v10; // x22

  v3 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWCert subject](self, "subject"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Certs/%@.cert"), v4));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "URLByAppendingPathComponent:", v5));
  v7 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "path"));
  v9 = -[NSFileManager fileExistsAtPath:](v7, "fileExistsAtPath:", v8);
  objc_release(v8);
  objc_release(v7);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    -[NSFileManager removeItemAtURL:error:](v10, "removeItemAtURL:error:", v6, 0);
    objc_release(v10);
  }
  objc_release(v6);
  objc_release(v5);
  objc_release(v3);
}
