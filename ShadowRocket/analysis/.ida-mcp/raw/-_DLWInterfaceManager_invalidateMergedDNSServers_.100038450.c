// -[DLWInterfaceManager invalidateMergedDNSServers] @ 0x100038450
void __cdecl -[DLWInterfaceManager invalidateMergedDNSServers](DLWInterfaceManager *self, SEL a2)
{
  NSArray *DNSServers; // x0
  NSArray *directDNSServers; // x0
  NSArray *fallbackDNSServers; // x0
  NSArray *proxyDNSServers; // x0

  DNSServers = self->_DNSServers;
  self->_DNSServers = 0;
  objc_release(DNSServers);
  directDNSServers = self->_directDNSServers;
  self->_directDNSServers = 0;
  objc_release(directDNSServers);
  fallbackDNSServers = self->_fallbackDNSServers;
  self->_fallbackDNSServers = 0;
  objc_release(fallbackDNSServers);
  proxyDNSServers = self->_proxyDNSServers;
  self->_proxyDNSServers = 0;
  objc_release(proxyDNSServers);
}
