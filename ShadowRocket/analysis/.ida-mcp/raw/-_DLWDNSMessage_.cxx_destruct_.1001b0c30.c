// -[DLWDNSMessage .cxx_destruct] @ 0x1001b0c30
void __cdecl -[DLWDNSMessage .cxx_destruct](DLWDNSMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_addresses, 0);
  objc_storeStrong((id *)&self->_address, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_domain, 0);
}
