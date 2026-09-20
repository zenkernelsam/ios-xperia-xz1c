// -[DLWNetworkMessage address] @ 0x1001b0d30
NSString *__cdecl -[DLWNetworkMessage address](DLWNetworkMessage *self, SEL a2)
{
  DLWInterfaceManager *v2; // x19
  DLWNetworkPath *v3; // x20
  NSString *v4; // x21

  v2 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](v2, "networkPath"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath address](v3, "address"));
  objc_release(v3);
  objc_release(v2);
  return objc_autoreleaseReturnValue(v4);
}
