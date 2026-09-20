// -[DLWXHTTPSocket rawURLWithPath:] @ 0x1000334d8
id __cdecl -[DLWXHTTPSocket rawURLWithPath:](DLWXHTTPSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWXHTTPConfig *v5; // x20
  NSString *v6; // x0
  NSString *v7; // x22
  NSString *v8; // x21
  DLWXHTTPConfig *v9; // x23
  NSString *v10; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](v5, "authority"));
  v7 = v6;
  if ( v6 )
  {
    v8 = objc_retain(v6);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig host](v9, "host"));
    objc_release(v9);
  }
  objc_release(v7);
  objc_release(v5);
  v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("https://%@%@"), v8, v4));
  objc_release(v4);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v10);
}
