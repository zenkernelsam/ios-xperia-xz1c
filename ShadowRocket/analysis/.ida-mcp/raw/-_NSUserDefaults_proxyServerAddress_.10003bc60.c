// -[NSUserDefaults proxyServerAddress] @ 0x10003bc60
id __cdecl -[NSUserDefaults proxyServerAddress](NSUserDefaults *self, SEL a2)
{
  NSString *v2; // x19
  __CFString *v3; // x20
  _BOOL8 v4; // x0
  __int64 v5; // x1
  __int64 v7; // [xsp+Ch] [xbp-34h] BYREF
  unsigned int v8; // [xsp+1Ch] [xbp-24h]

  v2 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults stringForKey:](self, "stringForKey:", CFSTR("group.com.liguangming.ProxyServerAddress")));
  v3 = CFSTR("127.0.0.1");
  if ( -[NSString length](v2, "length") )
  {
    v4 = -[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("127.0.0.1"));
    if ( !v4 )
    {
      sub_100045F40(&v7, v4, v5);
      v3 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_1000460B0(v8));
    }
  }
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
