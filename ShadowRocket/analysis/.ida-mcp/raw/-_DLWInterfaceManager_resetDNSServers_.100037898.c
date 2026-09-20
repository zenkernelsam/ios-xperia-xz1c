// -[DLWInterfaceManager resetDNSServers] @ 0x100037898
// attributes: thunk
void __cdecl -[DLWInterfaceManager resetDNSServers](DLWInterfaceManager *self, SEL a2)
{
  -[DLWInterfaceManager invalidateMergedDNSServers](self, "invalidateMergedDNSServers");
}
