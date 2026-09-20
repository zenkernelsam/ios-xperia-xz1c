// -[DLWInterfaceManager .cxx_destruct] @ 0x100038f04
void __cdecl -[DLWInterfaceManager .cxx_destruct](DLWInterfaceManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_proxyDNSServers, 0);
  objc_storeStrong((id *)&self->_fallbackDNSServers, 0);
  objc_storeStrong((id *)&self->_directDNSServers, 0);
  objc_storeStrong((id *)&self->_DNSServers, 0);
  objc_storeStrong((id *)&self->_networkPath, 0);
  objc_storeStrong((id *)&self->_ssid, 0);
  objc_storeStrong((id *)&self->_networkPathMonitor, 0);
}
