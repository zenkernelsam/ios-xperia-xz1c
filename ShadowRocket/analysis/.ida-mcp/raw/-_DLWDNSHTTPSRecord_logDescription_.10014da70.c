// -[DLWDNSHTTPSRecord logDescription] @ 0x10014da70
id __cdecl -[DLWDNSHTTPSRecord logDescription](DLWDNSHTTPSRecord *self, SEL a2)
{
  void *v3; // x19
  __int64 v4; // x21
  NSString *v5; // x22
  NSArray *v6; // x21
  NSUInteger v7; // x22
  NSArray *v8; // x21
  NSString *v9; // x22
  NSArray *v10; // x21
  NSUInteger v11; // x22
  NSArray *v12; // x21
  NSString *v13; // x22
  NSArray *v14; // x21
  NSUInteger v15; // x22
  NSArray *v16; // x21
  NSString *v17; // x22
  NSData *v18; // x21
  NSUInteger v19; // x22
  NSData *v20; // x21

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  v4 = -[DLWDNSHTTPSRecord priority](self, "priority");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord targetName](self, "targetName"));
  objc_msgSend(v3, "appendFormat:", CFSTR("priority=%u target=%@"), v4, v5);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord alpn](self, "alpn"));
  v7 = -[NSArray count](v6, "count");
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord alpn](self, "alpn"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSArray componentsJoinedByString:](v8, "componentsJoinedByString:", CFSTR(",")));
    objc_msgSend(v3, "appendFormat:", CFSTR(" alpn=%@"), v9);
    objc_release(v9);
    objc_release(v8);
  }
  if ( -[DLWDNSHTTPSRecord noDefaultALPN](self, "noDefaultALPN") )
    objc_msgSend(v3, "appendString:", CFSTR(" no-default-alpn"));
  if ( -[DLWDNSHTTPSRecord port](self, "port") )
    objc_msgSend(v3, "appendFormat:", CFSTR(" port=%u"), -[DLWDNSHTTPSRecord port](self, "port"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord ipv4Hints](self, "ipv4Hints"));
  v11 = -[NSArray count](v10, "count");
  objc_release(v10);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord ipv4Hints](self, "ipv4Hints"));
    v13 = objc_retainAutoreleasedReturnValue(-[NSArray componentsJoinedByString:](v12, "componentsJoinedByString:", CFSTR(",")));
    objc_msgSend(v3, "appendFormat:", CFSTR(" ipv4hint=%@"), v13);
    objc_release(v13);
    objc_release(v12);
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord ipv6Hints](self, "ipv6Hints"));
  v15 = -[NSArray count](v14, "count");
  objc_release(v14);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord ipv6Hints](self, "ipv6Hints"));
    v17 = objc_retainAutoreleasedReturnValue(-[NSArray componentsJoinedByString:](v16, "componentsJoinedByString:", CFSTR(",")));
    objc_msgSend(v3, "appendFormat:", CFSTR(" ipv6hint=%@"), v17);
    objc_release(v17);
    objc_release(v16);
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord ech](self, "ech"));
  v19 = -[NSData length](v18, "length");
  objc_release(v18);
  if ( v19 )
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord ech](self, "ech"));
    objc_msgSend(v3, "appendFormat:", CFSTR(" ech=%lubytes"), -[NSData length](v20, "length"));
    objc_release(v20);
  }
  if ( -[DLWDNSHTTPSRecord ttl](self, "ttl") )
    objc_msgSend(v3, "appendFormat:", CFSTR(" ttl=%u"), -[DLWDNSHTTPSRecord ttl](self, "ttl"));
  return objc_autoreleaseReturnValue(v3);
}
