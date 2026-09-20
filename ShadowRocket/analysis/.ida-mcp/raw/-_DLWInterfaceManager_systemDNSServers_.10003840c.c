// -[DLWInterfaceManager systemDNSServers] @ 0x10003840c
id __cdecl -[DLWInterfaceManager systemDNSServers](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath systemDNSServers](v2, "systemDNSServers"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
