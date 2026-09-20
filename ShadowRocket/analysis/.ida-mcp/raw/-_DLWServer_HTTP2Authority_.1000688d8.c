// -[DLWServer HTTP2Authority] @ 0x1000688d8
id __cdecl -[DLWServer HTTP2Authority](DLWServer *self, SEL a2)
{
  NSDictionary *v3; // x21
  __CFString *v4; // x20
  NSString *v5; // x20
  unsigned int v6; // w21
  __CFString *v7; // x0
  NSString *v8; // x20
  unsigned int v9; // w21
  __CFString *v10; // x0
  NSString *v11; // x21
  NSString *v12; // x19

  if ( -[DLWServer supportsPlugin](self, "supportsPlugin") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v4 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("host")));
    objc_release(v3);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    v6 = (unsigned int)objc_msgSend(CFSTR("h2"), "isEqualToString:", v5);
    objc_release(v5);
    if ( v6 )
    {
      v7 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
      v4 = v7;
      if ( !v7 || !-[__CFString length](v7, "length") )
      {
        objc_release(v4);
        v4 = CFSTR("www.example.com");
      }
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
      v9 = (unsigned int)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v8);
      objc_release(v8);
      if ( v9 )
        v10 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
      else
        v10 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](self, "randomHost"));
      v4 = v10;
    }
  }
  if ( !-[__CFString length](v4, "length") )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](self, "peer"));
    objc_release(v4);
    v4 = (__CFString *)v11;
  }
  if ( !-[__CFString length](v4, "length") )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    objc_release(v4);
    v4 = (__CFString *)v12;
  }
  return objc_autoreleaseReturnValue(v4);
}
