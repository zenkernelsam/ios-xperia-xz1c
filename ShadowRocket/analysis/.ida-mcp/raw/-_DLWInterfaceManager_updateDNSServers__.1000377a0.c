// -[DLWInterfaceManager updateDNSServers:] @ 0x1000377a0
void __cdecl -[DLWInterfaceManager updateDNSServers:](DLWInterfaceManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWNetworkPath *v5; // x19

  v4 = objc_retain(a3);
  -[DLWInterfaceManager invalidateMergedDNSServers](self, "invalidateMergedDNSServers");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  -[DLWNetworkPath updateDNSServers:](v5, "updateDNSServers:", v4);
  objc_release(v4);
  objc_release(v5);
}
