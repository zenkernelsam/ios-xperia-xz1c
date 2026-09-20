// -[NSUserDefaults supportsHTTPProxy] @ 0x10003bd14
bool __cdecl -[NSUserDefaults supportsHTTPProxy](NSUserDefaults *self, SEL a2)
{
  NSString *v2; // x0
  NSString *v3; // x19
  unsigned int v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults stringForKey:](self, "stringForKey:", CFSTR("group.com.liguangming.ProxyServerType")));
  v3 = v2;
  if ( v2 )
    v4 = !-[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("None"));
  else
    LOBYTE(v4) = 1;
  objc_release(v3);
  return v4;
}
