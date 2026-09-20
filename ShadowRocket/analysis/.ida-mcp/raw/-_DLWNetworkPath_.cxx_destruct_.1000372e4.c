// -[DLWNetworkPath .cxx_destruct] @ 0x1000372e4
void __cdecl -[DLWNetworkPath .cxx_destruct](DLWNetworkPath *self, SEL a2)
{
  objc_storeStrong((id *)&self->_dnsServers, 0);
  objc_storeStrong((id *)&self->_interfaceName, 0);
  objc_storeStrong((id *)&self->_address, 0);
}
