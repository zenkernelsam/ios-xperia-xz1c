// -[DLWHostRecord queryCacheKeyForHost:] @ 0x100018d38
id __cdecl -[DLWHostRecord queryCacheKeyForHost:](DLWHostRecord *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *v5; // x0
  NSString *v6; // x20

  v4 = objc_retain(a3);
  if ( -[DLWHostRecord hasAssignedDNSServers](self, "hasAssignedDNSServers") )
    v5 = (NSString *)objc_retain(v4);
  else
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHostRecord queryValue](self, "queryValue"));
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
