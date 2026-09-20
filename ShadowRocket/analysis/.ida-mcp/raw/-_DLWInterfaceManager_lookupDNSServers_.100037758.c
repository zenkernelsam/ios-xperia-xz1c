// -[DLWInterfaceManager lookupDNSServers] @ 0x100037758
bool __cdecl -[DLWInterfaceManager lookupDNSServers](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v3; // x19
  unsigned __int8 v4; // w20

  -[DLWInterfaceManager invalidateMergedDNSServers](self, "invalidateMergedDNSServers");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v4 = -[DLWNetworkPath lookupDNSServers](v3, "lookupDNSServers");
  objc_release(v3);
  return v4;
}
