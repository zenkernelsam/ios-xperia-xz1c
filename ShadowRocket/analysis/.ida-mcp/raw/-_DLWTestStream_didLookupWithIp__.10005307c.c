// -[DLWTestStream didLookupWithIp:] @ 0x10005307c
void __cdecl -[DLWTestStream didLookupWithIp:](DLWTestStream *self, SEL a2, id a3)
{
  __CFString *v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22
  void *v7; // x0
  const __CFString *v8; // x8
  DLWServer *v9; // x21
  DLWSocketAddress *v10; // x21

  v4 = (__CFString *)objc_retain(a3);
  if ( -[__CFString length](v4, "length")
    && !(unsigned int)-[__CFString isEqualToString:](v4, "isEqualToString:", CFSTR("0.0.0.0")) )
  {
    v10 = objc_retainAutoreleasedReturnValue(
            +[DLWSocketAddress addressWithHost:port:](
              &OBJC_CLASS___DLWSocketAddress,
              "addressWithHost:port:",
              v4,
              -[DLWTestStream port](self, "port")));
    if ( v10 )
      -[DLWTestStream startWithAddress:](self, "startWithAddress:", v10);
    objc_release(v10);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      v7 = -[__CFString length](v4, "length");
      v8 = CFSTR("<no answer>");
      if ( v7 )
        v8 = v4;
      -[DLWLogger log:format:](v5, "log:format:", 0, CFSTR("%@ error => resolve fail => %@"), v6, v8);
      objc_release(v6);
      objc_release(v5);
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
    -[DLWServer setFails:](v9, "setFails:", (unsigned int)-[DLWServer fails](v9, "fails") + 1);
    objc_release(v9);
    -[DLWTestStream closeWithReason:](self, "closeWithReason:", CFSTR("resolve fail"));
  }
  objc_release(v4);
}
