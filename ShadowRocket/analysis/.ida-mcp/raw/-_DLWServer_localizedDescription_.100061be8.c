// -[DLWServer localizedDescription] @ 0x100061be8
id __cdecl -[DLWServer localizedDescription](DLWServer *self, SEL a2)
{
  NSString *v3; // x0
  __CFString *v4; // x19
  NSString *v5; // x22
  NSString *v6; // x20
  __CFString *v7; // x0
  __CFString *v8; // x22
  NSString *v9; // x21
  NSString *v10; // x23
  __CFString *v11; // x20
  __CFString *v12; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer title](self, "title"));
  v4 = (__CFString *)v3;
  if ( !v3 || !-[NSString length](v3, "length") )
  {
    if ( -[DLWServer isSubscribe](self, "isSubscribe") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      v6 = (NSString *)objc_retainAutoreleasedReturnValue(+[NSURL dlw_URLWithString:](&OBJC_CLASS___NSURL, "dlw_URLWithString:", v5));
      objc_release(v5);
      if ( v6 && (v7 = objc_retainAutoreleasedReturnValue(-[NSString host](v6, "host"))) != 0 )
      {
        v8 = v7;
        v9 = objc_retainAutoreleasedReturnValue(-[NSString host](v6, "host"));
        objc_release(v4);
        v4 = v8;
      }
      else
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      }
    }
    else
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer port](self, "port"));
      v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v6, v10));
      objc_release(v4);
      v4 = (__CFString *)v10;
    }
    objc_release(v4);
    objc_release(v6);
    v4 = (__CFString *)v9;
  }
  if ( v4 )
    v11 = v4;
  else
    v11 = &stru_100735290;
  v12 = objc_retainAutoreleaseReturnValue(v11);
  objc_release(v4);
  return v11;
}
