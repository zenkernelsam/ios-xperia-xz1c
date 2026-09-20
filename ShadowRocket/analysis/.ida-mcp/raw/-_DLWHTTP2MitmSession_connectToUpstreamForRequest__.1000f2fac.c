// -[DLWHTTP2MitmSession connectToUpstreamForRequest:] @ 0x1000f2fac size=0x118
void __cdecl -[DLWHTTP2MitmSession connectToUpstreamForRequest:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  NSString *v6; // x0
  NSString *v7; // x20
  char *v8; // x0
  unsigned __int16 v9; // w21
  char *v10; // x22
  NSString *v11; // x23
  NSString *v12; // x22

  v4 = objc_retain(a3);
  -[DLWHTTP2MitmSession setIsUpstreamConnecting:](self, "setIsUpstreamConnecting:", 1);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "authority"));
  objc_release(v4);
  if ( v5 )
    v6 = objc_retain(v5);
  else
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession targetHost](self, "targetHost"));
  v7 = v6;
  objc_release(v5);
  v8 = (char *)-[NSString rangeOfString:options:](v7, "rangeOfString:options:", CFSTR(":"), 4);
  if ( v8 == (char *)0x7FFFFFFFFFFFFFFFLL )
  {
    v9 = 443;
  }
  else
  {
    v10 = v8;
    v11 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v7, "substringFromIndex:", v8 + 1));
    v9 = (unsigned __int16)-[NSString intValue](v11, "intValue");
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v7, "substringToIndex:", v10));
    objc_release(v7);
    v7 = v12;
  }
  -[DLWHTTP2MitmSession connectToUpstreamHost:port:](self, "connectToUpstreamHost:port:", v7, v9);
  objc_release(v7);
}