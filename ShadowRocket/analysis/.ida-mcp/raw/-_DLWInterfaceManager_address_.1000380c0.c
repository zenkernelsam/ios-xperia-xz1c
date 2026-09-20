// -[DLWInterfaceManager address] @ 0x1000380c0
id __cdecl -[DLWInterfaceManager address](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath address](v2, "address"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
