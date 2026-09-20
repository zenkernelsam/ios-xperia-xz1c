// -[DLWInterfaceManager updateDNSServersWithPath:] @ 0x1000377f8
bool __cdecl -[DLWInterfaceManager updateDNSServersWithPath:](DLWInterfaceManager *self, SEL a2, id a3)
{
  id v4; // x21
  void *v5; // x19
  DLWNetworkPath *v6; // x20
  bool v7; // w20

  v4 = objc_retain(a3);
  -[DLWInterfaceManager invalidateMergedDNSServers](self, "invalidateMergedDNSServers");
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "systemDNSServers"));
  objc_release(v4);
  if ( objc_msgSend(v5, "count") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
    -[DLWNetworkPath updateDNSServers:](v6, "updateDNSServers:", v5);
    objc_release(v6);
  }
  v7 = objc_msgSend(v5, "count") != 0;
  objc_release(v5);
  return v7;
}
