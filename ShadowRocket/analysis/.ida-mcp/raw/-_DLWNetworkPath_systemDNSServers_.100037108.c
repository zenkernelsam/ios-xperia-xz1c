// -[DLWNetworkPath systemDNSServers] @ 0x100037108
id __cdecl -[DLWNetworkPath systemDNSServers](DLWNetworkPath *self, SEL a2)
{
  NSArray *v3; // x20
  NSUInteger v4; // x21
  NSArray *v6; // x0
  _QWORD v7[2]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath dnsServers](self, "dnsServers"));
  v4 = -[NSArray count](v3, "count");
  objc_release(v3);
  if ( v4 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWNetworkPath dnsServers](self, "dnsServers")));
  v7[0] = CFSTR("1.1.1.1");
  v7[1] = CFSTR("223.5.5.5");
  v6 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v7, 2));
  return objc_autoreleaseReturnValue(v6);
}
