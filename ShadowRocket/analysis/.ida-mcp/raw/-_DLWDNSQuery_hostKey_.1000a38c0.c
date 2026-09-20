// -[DLWDNSQuery hostKey] @ 0x1000a38c0
NSString *__cdecl -[DLWDNSQuery hostKey](DLWDNSQuery *self, SEL a2)
{
  NSString *v3; // x0
  NSString *v4; // x19
  NSString *v5; // x0
  NSString *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery cacheKey](self, "cacheKey"));
  v4 = v3;
  if ( v3 )
    v5 = objc_retain(v3);
  else
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
