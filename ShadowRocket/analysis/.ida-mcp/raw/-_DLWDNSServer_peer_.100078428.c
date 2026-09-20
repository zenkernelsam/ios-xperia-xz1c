// -[DLWDNSServer peer] @ 0x100078428
id __cdecl -[DLWDNSServer peer](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v3; // x19
  id v4; // x0
  void *v5; // x20
  NSString *v6; // x22
  NSDictionary *v7; // x21
  id v8; // x0
  void *v9; // x23
  NSString *v10; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("server-name")));
  v5 = v4;
  if ( v4 )
  {
    v6 = (NSString *)objc_retain(v4);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v8 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", CFSTR("sni")));
    v9 = v8;
    if ( v8 )
      v10 = (NSString *)objc_retain(v8);
    else
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
    v6 = v10;
    objc_release(v9);
    objc_release(v7);
  }
  objc_release(v5);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
