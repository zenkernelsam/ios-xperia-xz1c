// -[DLWNetworkMessage dns] @ 0x1001b0ce4
NSArray *__cdecl -[DLWNetworkMessage dns](DLWNetworkMessage *self, SEL a2)
{
  DLWInterfaceManager *v2; // x19
  NSArray *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager DNSServers](v2, "DNSServers"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
