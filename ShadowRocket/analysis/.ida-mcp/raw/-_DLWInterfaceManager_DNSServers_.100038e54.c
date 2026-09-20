// -[DLWInterfaceManager DNSServers] @ 0x100038e54
NSArray *__cdecl -[DLWInterfaceManager DNSServers](DLWInterfaceManager *self, SEL a2)
{
  NSArray *DNSServers; // x0

  DNSServers = self->_DNSServers;
  if ( !DNSServers )
  {
    -[DLWInterfaceManager mergeDNSServers](self, "mergeDNSServers");
    -[DLWInterfaceManager writeToDNSFile](self, "writeToDNSFile");
    DNSServers = self->_DNSServers;
  }
  return objc_retainAutoreleaseReturnValue(DNSServers);
}
